// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import android.Manifest
import android.content.ComponentName
import android.content.ContentUris
import android.net.Uri
import android.os.Bundle
import android.provider.MediaStore
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.MediaMetadata
import androidx.media3.common.Player
import androidx.media3.common.util.UnstableApi
import androidx.media3.session.MediaController
import androidx.media3.session.SessionToken
import com.google.common.util.concurrent.MoreExecutors
import kotlinx.coroutines.delay

@UnstableApi
class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    NowPlayingScreen()
                }
            }
        }
    }
}

private fun formatTime(ms: Long): String {
    if (ms == C.TIME_UNSET || ms < 0) return "--:--"
    val totalSeconds = ms / 1000
    return "%d:%02d".format(totalSeconds / 60, totalSeconds % 60)
}

@UnstableApi
@Composable
fun NowPlayingScreen() {
    val context = LocalContext.current
    var playing by remember { mutableStateOf(false) }
    var title by remember { mutableStateOf("Completely lossless. Beautifully simple.") }
    var artist by remember { mutableStateOf("") }
    var positionMs by remember { mutableLongStateOf(0L) }
    var durationMs by remember { mutableLongStateOf(C.TIME_UNSET) }
    var scrubbing by remember { mutableStateOf(false) }
    var scrubMs by remember { mutableLongStateOf(0L) }
    var controller by remember { mutableStateOf<MediaController?>(null) }

    DisposableEffect(Unit) {
        val token = SessionToken(context, ComponentName(context, PlaybackService::class.java))
        val future = MediaController.Builder(context, token).buildAsync()
        future.addListener(
            {
                val c = future.get()
                c.addListener(object : Player.Listener {
                    override fun onIsPlayingChanged(isPlaying: Boolean) {
                        playing = isPlaying
                    }

                    override fun onMediaMetadataChanged(metadata: MediaMetadata) {
                        metadata.title?.toString()?.takeIf { it.isNotBlank() }
                            ?.let { title = it }
                        artist = metadata.artist?.toString() ?: ""
                    }

                    override fun onMediaItemTransition(
                        mediaItem: MediaItem?,
                        reason: Int,
                    ) {
                        positionMs = 0L
                        durationMs = c.duration
                    }
                })
                controller = c
            },
            MoreExecutors.directExecutor(),
        )
        onDispose {
            controller?.release()
            controller = null
        }
    }

    // Poll position/duration for the seek bar.
    LaunchedEffect(controller) {
        while (true) {
            controller?.let {
                if (!scrubbing) positionMs = it.currentPosition
                durationMs = it.duration
            }
            delay(500)
        }
    }

    val picker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            title = uri.lastPathSegment ?: "Selected file"
            artist = ""
            controller?.let {
                it.setMediaItem(MediaItem.fromUri(uri))
                it.prepare()
                it.play()
            }
        }
    }

    var library by remember { mutableStateOf<List<Pair<String, Uri>>>(emptyList()) }
    val permission = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestPermission()
    ) { granted ->
        if (granted) {
            val found = mutableListOf<Pair<String, Uri>>()
            val collection = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
            context.contentResolver.query(
                collection,
                arrayOf(MediaStore.Audio.Media._ID, MediaStore.Audio.Media.TITLE),
                null, null, MediaStore.Audio.Media.TITLE + " ASC",
            )?.use { cursor ->
                val idCol = cursor.getColumnIndexOrThrow(MediaStore.Audio.Media._ID)
                val titleCol = cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.TITLE)
                while (cursor.moveToNext() && found.size < 500) {
                    found += cursor.getString(titleCol) to
                        ContentUris.withAppendedId(collection, cursor.getLong(idCol))
                }
            }
            library = found
        }
    }

    Column(
        modifier = Modifier.fillMaxSize().padding(horizontal = 32.dp, vertical = 24.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(text = "FlitzSound", style = MaterialTheme.typography.headlineLarge)
        Text(
            text = title,
            style = MaterialTheme.typography.titleMedium,
            textAlign = TextAlign.Center,
            modifier = Modifier.padding(top = 16.dp),
        )
        if (artist.isNotBlank()) {
            Text(
                text = artist,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                textAlign = TextAlign.Center,
            )
        }

        val duration = if (durationMs == C.TIME_UNSET) 0L else durationMs
        val shownMs = if (scrubbing) scrubMs else positionMs
        Slider(
            value = if (duration > 0) {
                (shownMs.toFloat() / duration.toFloat()).coerceIn(0f, 1f)
            } else {
                0f
            },
            onValueChange = { fraction ->
                scrubbing = true
                scrubMs = (fraction * duration).toLong()
            },
            onValueChangeFinished = {
                controller?.seekTo(scrubMs)
                positionMs = scrubMs
                scrubbing = false
            },
            enabled = duration > 0,
            modifier = Modifier.fillMaxWidth().padding(top = 12.dp),
        )
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text(
                text = formatTime(shownMs),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            Text(
                text = formatTime(durationMs),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }

        Row(
            modifier = Modifier.padding(top = 8.dp),
            horizontalArrangement = Arrangement.spacedBy(12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = { controller?.seekToPreviousMediaItem() }) {
                Text(text = "Previous")
            }
            Button(onClick = {
                controller?.let { if (it.isPlaying) it.pause() else it.play() }
            }) {
                Text(text = if (playing) "Pause" else "Play")
            }
            TextButton(onClick = { controller?.seekToNextMediaItem() }) {
                Text(text = "Next")
            }
        }

        Row(
            modifier = Modifier.padding(top = 16.dp),
            horizontalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            Button(
                onClick = { picker.launch(arrayOf("audio/*", "application/octet-stream")) },
            ) {
                Text(text = "Open audio file")
            }
            Button(
                onClick = { permission.launch(Manifest.permission.READ_MEDIA_AUDIO) },
            ) {
                Text(text = "Load library")
            }
        }
        LazyColumn(modifier = Modifier.weight(1f).padding(top = 12.dp)) {
            items(library) { (name, uri) ->
                Text(
                    text = name,
                    modifier = Modifier.clickable {
                        title = name
                        artist = ""
                        controller?.let {
                            val index = library.indexOfFirst { entry -> entry.second == uri }
                            it.setMediaItems(
                                library.map { entry -> MediaItem.fromUri(entry.second) },
                                index.coerceAtLeast(0), 0L,
                            )
                            it.prepare()
                            it.play()
                        }
                    }.padding(vertical = 8.dp),
                )
            }
        }
    }
}
