# Untitled Goose Game — Mod Menu Android (GitHub Actions)

Projeto pronto para compilar 100% pelo celular usando **GitHub Actions** (sem precisar de PC).

## 1. Como compilar no GitHub pelo celular
1. Crie uma conta gratuita no **GitHub** e crie um novo repositório (público ou privado).
2. Envie todos os arquivos deste ZIP para o repositório (mantenha a pasta `.github/workflows/build.yml`).
3. Abra a aba **Actions** no repositório do GitHub, clique em **Build Goose Mod Menu** e depois em **Run workflow**.
4. Quando terminar (cerca de 2 minutos), baixe o arquivo **GooseModMenu-Android** na seção **Artifacts**.

## 2. Como colocar no APK pelo celular (MT Manager ou APKTool M)
No pacote baixado do GitHub Actions você terá:
- `lib/arm64-v8a/libGooseModMenu.so`
- `lib/armeabi-v7a/libGooseModMenu.so`
- `classes2.dex`

Passos no **MT Manager** ou **APKTool M**:
1. Abra o seu APK (`com.dalmac.untitledgooseport`).
2. Copie `libGooseModMenu.so` para dentro de `lib/arm64-v8a/` e `lib/armeabi-v7a/`.
3. Coloque `classes2.dex` na raiz do APK (ao lado de `classes.dex`).
4. No `AndroidManifest.xml`, adicione a permissão de janela flutuante antes de `<application>`:
   ```xml
   <uses-permission android:name="android.permission.SYSTEM_ALERT_WINDOW"/>
   ```
5. Abra `classes.dex` -> `com.dalmac.untitledgooseport.UnityPlayerActivity` (em Smali) e, dentro do método `onCreate(Landroid/os/Bundle;)V`, adicione logo após o `invoke-super`:
   ```smali
   invoke-static {p0}, Lcom/goosemod/MenuService;->Start(Landroid/app/Activity;)V
   ```
6. Salve e **assine o APK**, depois instale no Moto G15 (autorize "Sobrepor a outros apps" ao abrir o jogo).
