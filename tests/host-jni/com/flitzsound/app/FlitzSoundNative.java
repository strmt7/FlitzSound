// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2027 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
// Host-JVM qualification only: no Android ART, device, file audio or playback.
package com.flitzsound.app;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.HexFormat;

public final class FlitzSoundNative {
    private native int abiVersion();
    private native String[] readTags(byte[] data);

    private static final class Gate extends RuntimeException {
        private static final long serialVersionUID = 1L;
        final String id;
        Gate(String id) { this.id = id; }
    }

    private static void require(boolean ok, String id) {
        if (!ok) throw new Gate(id);
    }

    private static byte[] header(byte[]... tags) {
        final int prefix = 86;
        int length = prefix;
        if (tags.length != 0) {
            length = Math.addExact(length, 12);
            for (byte[] tag : tags) length = Math.addExact(length, Math.addExact(4, tag.length));
        }
        require(length <= 65536 && tags.length <= 2048, "fixture-bounds");
        ByteBuffer b = ByteBuffer.allocate(length).order(ByteOrder.LITTLE_ENDIAN);
        b.put(new byte[] {'F', 'L', 'S', 'N', 'D', 0, 0, 1});
        b.putShort((short)0).putShort((short)1);
        b.putInt(0).putInt(0).putInt(length);
        b.putInt(0x80000001).putInt(54);
        b.putInt(44100).put((byte)1).put((byte)16).putInt(0).putLong(0).putInt(1);
        b.put(new byte[32]);
        require(b.position() == prefix, "stream-info-extent");
        if (tags.length != 0) {
            b.putInt(2).putInt(length - prefix - 8).putInt(tags.length);
            for (byte[] tag : tags) b.putInt(tag.length).put(tag);
        }
        require(b.position() == length, "header-extent");
        return b.array();
    }

    private static byte[] hex(String s) { return HexFormat.of().parseHex(s); }

    private static void exact(String[] actual, String[] expected, String id) {
        require(actual != null && Arrays.equals(actual, expected), id);
    }

    public static void main(String[] args) {
        try {
            run(args);
        } catch (Gate failure) {
            System.err.println("SOUND_HOST_JNI_METADATA_HOLD case=" + failure.id);
            System.exit(1);
        } catch (Exception | LinkageError failure) {
            System.err.println("SOUND_HOST_JNI_METADATA_HOLD case=runtime");
            System.exit(1);
        }
    }

    private static void run(String[] args) throws Exception {
        require(args.length == 2 && (args[1].equals("selected") || args[1].equals("legacy-nul")), "args");
        // The qualification launcher supplies one explicit absolute library
        // from its fresh owned build. There is no library-name search.
        require(Runtime.version().feature() == 17, "runtime-major");
        require(java.nio.file.Path.of(args[0]).isAbsolute(), "library-path");
        System.load(args[0]);
        FlitzSoundNative n = new FlitzSoundNative();
        require(n.abiVersion() == 1, "abi1");
        byte[] title = hex("5449544c453d70726500706f7374");
        if (args[1].equals("legacy-nul")) {
            exact(n.readTags(header(title)), new String[]{"TITLE=pre"}, "legacy-nul-prefix");
            System.out.println("SOUND_HOST_JNI_LEGACY_NUL_TRUNCATION_REPRODUCED");
            return;
        }

        byte[] artist = hex("4152544953543dc2a2e282acf0908080f09f9880f48fbfbf");
        byte[] empty = hex("434f4d4d454e543d");
        byte[] nameNul = hex("4e00414d453d76616c75653d776974683d657175616c73");
        byte[] positive = header(title, artist, empty, nameNul);
        require(positive.length == 183 && HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(positive))
            .equals("4bf6a2a5b189c38d562cde928fcd3c170853403eca2663af16efeb332bd17a14"), "fixture-sha");
        String[] want = {
            "TITLE=pre" + (char)0 + "post",
            "ARTIST=" + (char)0x00a2 + (char)0x20ac
                + new String(Character.toChars(0x10000))
                + new String(Character.toChars(0x1f600))
                + new String(Character.toChars(0x10ffff)),
            "COMMENT=",
            "N" + (char)0 + "AME=value=with=equals"
        };
        exact(n.readTags(positive), want, "four-exact-tags");
        byte[] trailing = Arrays.copyOf(positive, positive.length + 1);
        trailing[positive.length] = (byte)0xff;
        exact(n.readTags(trailing), want, "header-only");
        exact(n.readTags(header()), new String[0], "no-tags");
        exact(n.readTags(new byte[0]), new String[0], "empty-input");
        exact(n.readTags(null), new String[0], "null-input");
        exact(n.readTags(Arrays.copyOf(positive, 23)), new String[0], "truncated-prefix");
        byte[] badExtent = positive.clone();
        ByteBuffer.wrap(badExtent).order(ByteOrder.LITTLE_ENDIAN).putInt(20, 0x04000001);
        exact(n.readTags(badExtent), new String[0], "bad-extent");
        for (String invalid : new String[]{"583d80", "583dc080", "583deda080", "583df4908080", "583df09080"})
            exact(n.readTags(header(hex(invalid))), new String[0], "invalid-utf8");
        // Force substantially more local jstring references than JNI's
        // guaranteed minimum, preserving every ordered element exactly.
        byte[][] many = new byte[1024][];
        String[] manyExpected = new String[many.length];
        for (int i = 0; i < many.length; ++i) {
            manyExpected[i] = "X=" + i;
            many[i] = manyExpected[i].getBytes(StandardCharsets.US_ASCII);
        }
        exact(n.readTags(header(many)), manyExpected, "local-reference-retirement");
        System.out.println("SOUND_HOST_JNI_SIZED_UTF8_METADATA 4 tags 5 invalid 1024 ordered PASS");
    }
}
