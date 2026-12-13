# Untitled Goose Game — Mod Menu Automático (GitHub Actions)

Este projeto compila o Mod Menu, baixa o seu APK original da Release do GitHub, injeta tudo, clona o pacote, troca o ícone e entrega o **APK final assinado** pronto para instalar.

## Passo a passo pelo celular
1. Crie um repositório no GitHub e envie todos os arquivos deste ZIP (mantendo as pastas `.github/workflows/`, `scripts/`, `icon/`, `native/` e `java/`).
2. No mesmo repositório, abra **Releases -> Create a new release**:
   - Tag: `base-apk`
   - Anexe o seu APK original (~403 MB) e publique a Release.
3. Vá na aba **Actions**, clique em **Build & Patch Goose Mod Menu APK** e depois em **Run workflow**.
   - Você pode manter os valores padrão (`base-apk`, `com.dalmac.untitledgoosemod`, `Goose Mod Menu`) ou personalizar.
4. Aguarde a conclusão e baixe **GooseModMenu-Patched-APK** na seção **Artifacts** (descompacte e instale o `GooseModMenu-Patched.apk` no Moto G15 ao lado do jogo original!).
