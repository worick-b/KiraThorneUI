# ============================================================================
# Regras ProGuard / R8 genéricas para KiraThorneUI (KTUI C++20 Android)
# ============================================================================

# 1. Protege callbacks chamados pelo C++ -> Java/Kotlin (via GetMethodID)
-keepclassmembers class * {
    # Renderização e teclado virtual (usados diretamente na MainActivity)
    public void requestRenderFromNative();
    public void setKeyboardVisible(boolean);

    # Utilitários opcionais do host (caso implementados em outros apps)
    public void setKeepScreenOn(boolean);
    public void copyToClipboard(java.lang.String);
    public java.lang.String getClipboardText();
    public void openUrl(java.lang.String);
    public void checkGitHubUpdate(java.lang.String);
    public boolean hasStoragePermission();
    public void openStoragePermission();

    # Padrão genérico para qualquer callback customizado (ex: rasterização de glifos)
    public * *FromNative(...);
}

# 2. Protege métodos native/external (Java/Kotlin -> C++) contra remoção/renomeação
# Cobre nativeInit, nativeDestroy, nativeResize, nativeRender, nativeTouch, nativeTextCommit, nativeKeySpecial, etc.
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# 3. Protege Activity e Service contra remoção de ciclo de vida e pontes de mídia
-keep class * extends android.app.Activity {
    public <methods>;
}
-keep class * extends android.app.Service {
    public static <methods>;
    public <methods>;
}
