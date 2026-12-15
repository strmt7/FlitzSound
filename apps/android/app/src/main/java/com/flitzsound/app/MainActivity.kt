// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import android.content.ComponentName
import android.net.Uri
import android.Manifest
import android.content.ContentUris
import android.os.Bundle
import android.provider.MediaStore
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.media3.common.MediaItem
import androidx.media3.common.util.UnstableApi
import androidx.media3.session.MediaController
import androidx.media3.session.SessionToken
import com.google.common.util.concurrent.MoreExecutors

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

@UnstableApi
@Composable
fun NowPlayingScreen() {
    val context = LocalContext.current
    var playing by remember { mutableStateOf(false) }
    var title by remember { mutableStateOf("Completely lossless. Beautifully simple.") }
    var controller by remember { mutableStateOf<MediaController?>(null) }

    DisposableEffect(Unit) {
        val token = SessionToken(context, ComponentName(context, PlaybackService::class.java))
        val future = MediaController.Builder(context, token).buildAsync()
        future.addListener(
            { controller = future.get() },
            MoreExecutors.directExecutor(),
        )
        onDispose {
            controller?.release()
            controller = null
        }
    }

    val picker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            title = uri.lastPathSegment ?: "Selected file"
            controller?.let {
                it.setMediaItem(MediaItem.fromUri(uri))
                it.prepare()
                it.play()
                playing = true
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
        modifier = Modifier.fillMaxSize().padding(32.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(text = "FlitzSound", style = MaterialTheme.typography.headlineLarge)
        Text(
            text = title,
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        Button(
            onClick = { picker.launch(arrayOf("audio/*", "application/octet-stream")) },
            modifier = Modifier.padding(top = 24.dp),
        ) {
            Text(text = "Open audio file")
        }
        Button(
            onClick = { permission.launch(Manifest.permission.READ_MEDIA_AUDIO) },
            modifier = Modifier.padding(top = 12.dp),
        ) {
            Text(text = "Load library")
        }
        LazyColumn(modifier = Modifier.weight(1f).padding(top = 12.dp)) {
            items(library) { (name, uri) ->
                Text(
                    text = name,
                    modifier = Modifier.clickable {
                        title = name
                        controller?.let {
                            val index = library.indexOfFirst { entry -> entry.second == uri }
                            it.setMediaItems(
                                library.map { entry -> MediaItem.fromUri(entry.second) },
                                index.coerceAtLeast(0), 0L,
                            )
                            it.prepare()
                            it.play()
                            playing = true
                        }
                    }.padding(vertical = 8.dp),
                )
            }
        }
        Button(
            onClick = {
                controller?.let {
                    if (it.isPlaying) it.pause() else it.play()
                    playing = !playing
                }
            },
            modifier = Modifier.padding(top = 12.dp),
        ) {
            Text(text = if (playing) "Pause" else "Play")
        }
    }
}
