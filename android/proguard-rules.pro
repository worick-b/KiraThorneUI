# ============================================================================
# Regras ProGuard / R8 para KiraThorneUI (KTUI C++20 Android Backend)
# ============================================================================

# 1. Protege callbacks chamados pelo C++ -> Java/Kotlin (via GetMethodID)
-keepclassmembers class * {
    # Renderização e ciclo de vida da UI (onRequestRedraw)
    public void requestRenderFromNative();
    public void setKeepScreenOn(boolean);

    # Teclado virtual / IME (onShowKeyboard)
    public void setKeyboardVisible(boolean);
    public void showSoftKeyboard();
    public void hideSoftKeyboard();

    # Área de transferência (GetClipboardUtf8 / SetClipboardUtf8)
    public void copyToClipboard(java.lang.String);
    public java.lang.String getClipboardText();
    public java.lang.String pasteFromClipboard();

    # Rasterização de glifos CJK/Emoji para o Atlas LRU 2048x2048 (onRasterizeGlyph)
    public byte[] rasterizeGlyph(int, int);
    public int[] rasterizeGlyphPixels(int, int);
    public android.graphics.Bitmap renderGlyphBitmap(int, int);

    # Utilitários de sistema, permissões e rede
    public void openUrl(java.lang.String);
    public void checkGitHubUpdate(java.lang.String);
    public boolean hasStoragePermission();
    public void openStoragePermission();

    # Padrões genéricos para pontes JNI customizadas do host
    public * *FromNative(...);
    public * *ToNative(...);
}

# 2. Protege métodos native (Java/Kotlin -> C++) contra remoção/renomeação pelo R8
# Cobre OnTouchDown, OnTouchMove, OnTouchUp, OnTextCommit, OnKeyBackspace, OnKeyEnter, OnBackPressed, etc.
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# 3. Protege classes de gráficos/bitmaps usadas caso a rasterização de glifos use Canvas/Paint no Java
-keepclassmembers class android.graphics.Bitmap {
    public void copyPixelsToBuffer(java.nio.Buffer);
    public int getWidth();
    public int getHeight();
}

# 4. Protege Activity, SurfaceView/GLSurfaceView, Service e ponte de mídia em segundo plano
-keep class * extends android.app.Activity {
    public <methods>;
}
-keep class * extends android.app.Service {
    public static <methods>;
    public <methods>;
}
-keep class * extends android.opengl.GLSurfaceView {
    public <methods>;
}
