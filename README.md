# vroid_huion_8192 — HuionInkBridge

Bridge experimental em C++17/Win32 para WinTab, Windows Ink e VRoid Studio.

## Estado do repositório

O código-fonte da **v1.00 RC** está disponível no [ZIP da conversa do ChatGPT]. O repositório contém atualmente a documentação inicial e o script `scripts/import-v100.ps1` para importar o ZIP localmente; **o código-fonte completo ainda não foi publicado neste repositório**.

## Importar os arquivos-fonte

Baixe o arquivo `HuionInkBridge-v100.zip` da conversa e, em PowerShell com Git instalado, execute:

```powershell
.\scripts\import-v100.ps1 -ZipPath "C:\caminho\HuionInkBridge-v100.zip"
```

Esse script copia os fontes, cria `.gitignore` e faz `git push` usando sua autenticação local do GitHub. Execute-o em uma cópia local do repositório.

## Compilação após importação

Requer Windows x64, CMake, MSVC, Git e conexão à internet para obter MinHook v1.3.4.

```powershell
.\build-test.ps1
.\build\Release\BridgeGUI.exe
```

## Segurança e limitações

**Protótipo de pesquisa não validado no Windows com a Huion Kamvas 13 e o VRoid Studio.** Hooks IL2CPP são experimentais e dependem da versão exata dos binários.

Não publique `GameAssembly.dll`, `UnityPlayer.dll`, `global-metadata.dat` nem outros binários proprietários do VRoid. As DLLs originais não são modificadas pelo projeto.
