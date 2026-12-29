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

public class DeluxeActivity extends SDLActivity {
    private static final int IMPORT = 22, EXPORT = 23;
    private String exportPath;

    @Override protected String[] getArguments() {
        return new String[] {new File(getFilesDir(), "game.nes").getAbsolutePath()};
    }

    public void requestPack() {
        runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("*/*");
            startActivityForResult(intent, IMPORT);
        });
    }

    public void exportPack(String path) {
        runOnUiThread(() -> {
            exportPath = path;
            Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("application/octet-stream");
            intent.putExtra(Intent.EXTRA_TITLE, new File(path).getName());
            startActivityForResult(intent, EXPORT);
        });
    }

    private void copy(InputStream in, OutputStream out) throws java.io.IOException {
        byte[] buffer = new byte[8192];
        int n;
        int total = 0;
        while ((n = in.read(buffer)) != -1) {
            if ((total += n) >= 524288) throw new java.io.IOException("Archivo demasiado grande");
            out.write(buffer, 0, n);
        }
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != Activity.RESULT_OK || data == null || data.getData() == null) {

            return;
        }
        Uri uri = data.getData();
        try {
            if (request == IMPORT) {
                File saved = new File(getCacheDir(), "imported.aic");
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(saved)) { copy(in, out); }
                SDLActivity.onNativeDropFile(saved.getAbsolutePath());
            } else if (request == EXPORT && exportPath != null) {
                try (InputStream in = new FileInputStream(exportPath);
                     OutputStream out = getContentResolver().openOutputStream(uri)) { copy(in, out); }
                Toast.makeText(this, "Archivo exportado", Toast.LENGTH_SHORT).show();
            }
        } catch (Exception error) {

            Toast.makeText(this, "Error de archivo: " + error.getMessage(), Toast.LENGTH_LONG).show();
        }
    }
}
