package org.libsdl.app;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Toast;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;

public class RomActivity extends Activity {
    private static final int ROM = 21;
    private static final String ROM_SHA256 = "540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11";

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (validRom(new File(getFilesDir(), "game.nes"))) play();
        else if (state == null) requestRom();
    }
    private void play() {
        startActivity(new Intent(this, DeluxeActivity.class));
        finish();
    }
    public void requestRom() {
        runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("*/*");
            startActivityForResult(intent, ROM);
        });
    }

    private boolean validRom(File file) {
        if (!file.isFile() || file.length() != 65552) return false;
        try (InputStream in = new FileInputStream(file)) {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] buffer = new byte[8192];
            int n;
            while ((n = in.read(buffer)) != -1) digest.update(buffer, 0, n);
            StringBuilder hex = new StringBuilder();
            for (byte b : digest.digest()) hex.append(String.format("%02x", b & 255));
            return ROM_SHA256.equals(hex.toString());
        } catch (Exception ignored) { return false; }
    }

    private void copy(InputStream in, OutputStream out) throws java.io.IOException {
        byte[] buffer = new byte[8192];
        int n;
        int total = 0;
        while ((n = in.read(buffer)) != -1) {
            if ((total += n) > 65552) throw new java.io.IOException();
            out.write(buffer, 0, n);
        }
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != Activity.RESULT_OK || data == null || data.getData() == null) {
            if (request == ROM) finish();
            return;
        }
        Uri uri = data.getData();
        try {
            if (request == ROM) {
                File candidate = new File(getCacheDir(), "selected.nes");
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(candidate)) { copy(in, out); }
                if (!validRom(candidate)) {
                    candidate.delete();
                    Toast.makeText(this, "Se necesita Adventure Island Classic (Europe).nes", Toast.LENGTH_LONG).show();
                    requestRom();
                    return;
                }
                File saved = new File(getFilesDir(), "game.nes");
                try (InputStream in = new FileInputStream(candidate);
                     OutputStream out = new FileOutputStream(saved)) { copy(in, out); }
                candidate.delete();
                play();
            }
        } catch (Exception e) {
            Toast.makeText(this, "No se pudo leer la ROM", Toast.LENGTH_LONG).show();
            requestRom();
        }
    }
}
