# ER Anatomy Lab — インストール手順 / Install Guide (v0.6.0)

## macOS（macOS 11 以降 / Apple Silicon & Intel）

### 1. インストーラー版（`.pkg`）を使う場合
1. `ERAnatomyLab-0.6.0-mac.pkg` を開く。
2. 未公証の警告が出た場合は、ファイルを **右クリック（Control+クリック）→「開く」** で開く。
3. 画面の指示に従ってインストール（AU / VST3 / Standalone を選択可能）。
4. DAW を再起動し、プラグインを再スキャンする。

### 2. 手動インストール版（`.zip`）を使う場合
1. `ERAnatomyLab-0.6.0-mac.zip` を展開し、各ファイルをコピーする：
   - `ER Anatomy Lab.component` → `~/Library/Audio/Plug-Ins/Components/`
   - `ER Anatomy Lab.vst3` → `/Library/Audio/Plug-Ins/VST3/`（または `~/Library/Audio/Plug-Ins/VST3/`）
   - `ER Anatomy Lab.app` → `/Applications/`（単体起動用・任意）
2. ターミナルで検疫フラグを外す：
   ```zsh
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ER Anatomy Lab.component" /Library/Audio/Plug-Ins/VST3/"ER Anatomy Lab.vst3" ~/Library/Audio/Plug-Ins/VST3/"ER Anatomy Lab.vst3" /Applications/"ER Anatomy Lab.app"
   ```
3. DAW を再起動してプラグインを再スキャンする（AU が出ない場合は `killall -9 AudioComponentRegistrar` を実行）。

---

## Windows 10 / 11（64-bit）※実機未検証

> **注意**：Windows 版は GitHub Actions 上での自動ビルドのみで、実機での動作確認は行っていません。

1. `ERAnatomyLab-0.6.0-win64.exe` を実行（「Windows によって PC が保護されました」と出た場合は「詳細情報」→「実行」）。
2. 手動 `.zip` 版の場合は展開前に右クリック → プロパティ →「許可する」にチェックを入れてから `ER Anatomy Lab.vst3` を `C:\Program Files\Common Files\VST3` へコピー。
3. DAW で VST3 プラグインを再スキャンする。
