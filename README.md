# ER Anatomy Lab（JUCE プラグイン）

by Johan Plus Kei — 初期反射（Early Reflections = ER）の成り立ちを、部屋モデル（ROOM）・アルゴリズム（PATTERN）・実測 IR（IR）の3つの視点から「組み立てて・見て・聴いて」学べる初期反射専用プラグイン（VST3 / AU / Standalone）。

![ER Anatomy Lab](docs/screenshot-main.png)

![HARDWARE PANEL](docs/screenshot-panel.png)

🔗 **学習ラボ・関連ページ / Learning labs & links：** [Learning labs（GitHub Pages）](https://kazufumi01.github.io/) ・ [初期反射（ER）ノート（Web 学習版）](https://kazufumi01.github.io/er-note/) ・ [目次・解説記事（Seesaa・日本語）](https://jpk.seesaa.net/article/521891797.html)

## ⬇️ ダウンロード / Download

**[最新版をダウンロード / Download latest](https://github.com/kazufumi01/ERAnatomyLab/releases/latest)** — 無料配布中 / Free

| | 手動インストール（おすすめ） | インストーラー |
|---|---|---|
| **Mac**（macOS 11+, Apple Silicon / Intel） | [`ERAnatomyLab-0.6.0-mac.zip`](https://github.com/kazufumi01/ERAnatomyLab/releases/latest/download/ERAnatomyLab-0.6.0-mac.zip) | [`ERAnatomyLab-0.6.0-mac.pkg`](https://github.com/kazufumi01/ERAnatomyLab/releases/latest/download/ERAnatomyLab-0.6.0-mac.pkg) |
| **Windows**（10 / 11, 64bit）⚠️未検証 | [`ERAnatomyLab-0.6.0-win64.zip`](https://github.com/kazufumi01/ERAnatomyLab/releases/latest/download/ERAnatomyLab-0.6.0-win64.zip) | [`ERAnatomyLab-0.6.0-win64.exe`](https://github.com/kazufumi01/ERAnatomyLab/releases/latest/download/ERAnatomyLab-0.6.0-win64.exe) |

- インストール方法：**[INSTALL.md](INSTALL.md)**（日本語 / English）
- ⚠️ **Windows 版は実機での動作確認ができていません**（自動ビルドで作成。VST3 と Standalone）。 / The Windows build is untested on real hardware.
- Apple の公証・Windows のコード署名をしていないため、初回のみ警告が出ます。
- 不具合・要望は [Issues](https://github.com/kazufumi01/ERAnatomyLab/issues) へ。

---

## 主な機能

- **3つの ER ソースを行き来して比較**
  - **ROOM**：直方体ルームの鏡像法（寸法・壁と床の材質・音源／リスナー位置・反射次数）から物理的な初期反射を生成
  - **PATTERN**：9パラメーターの初期反射ジェネレーター。定番デジタル機の特徴も PATTERN + COLOR で再現
  - **IR**：手持ちのインパルス応答を読み込み、反射タップ抽出または ER 窓の畳み込みで再生。IR から PATTERN への自動フィットにも対応
- **時代ごとのハードウェア操作パネル（9タイプ・24プログラム）**
  - 1950年代プレート〜1970–80年代デジタル機〜2000年代プロセッサーの操作体系を再現したフェイスプレートを搭載
  - パネル上の各ノブ／フェーダーを動かすと、対応する内部パラメーター（PATTERN / VOICE）が連動してハイライト表示され、名機のつまみが裏側で何を動かしているかを視覚的に理解可能
- **共通シェイピング & 時代カラー**
  - **VOICE**：Predelay、Size、Width、Diffusion、バターワース Low / High Cut（6〜48 dB/oct 切替・特性グラフ＆スペクトラム表示）、ER Level
  - **COLOR**：Bandwidth、Bits、Wander（時代プリセット連動でフレームの色温度も変化）
- **見る・聴き比べる・書き出す**
  - エコーグラム／スペクトログラム／ウォーターフォール（CSD）の3表示。直前の状態が破線で重なり変化が一目瞭然
  - 「What you hear now」：現在の初期反射の性質と直前の操作による音の変化を言葉でリアルタイム解説
  - **Auto Level**：ROOM / PATTERN / IR の切替時に聴感レベルを自動追従し、音量差に惑わされずに空間の質感を比較可能（クリックレス切替対応）
  - **Tail Preview**：初期反射の後ろにつながる簡易 8 ライン FDN テールを確認可能
  - **IR 書き出し**：WAV（ER のみ／Direct + ER、Tail Preview 付加可、44.1–96 kHz、24-bit / 32-bit float、ノーマライズ対応）
  - 14ステップのレッスン＆耳トレ、日本語 / English ヘルプ切替、Undo / Redo、キーボード微調整対応

---

## ビルド

```bash
./build.sh            # 手元の JUCE（~/Documents/jpkplugins/JUCE）を使う。無ければ CMake が JUCE 9.0.4 を取得
```

- Windows は GitHub Actions（`.github/workflows/build-win.yml`、手動実行）で VST3 / Standalone をビルドし、Inno Setup でインストーラーを作成
- Mac のインストーラー作成：`packaging/mac/build_pkg.sh [version]` ／ `packaging/mac/build_zip.sh [version]`（出力は `dist/`）

## ライセンス

JUCE は **Starter ライセンス** で使用。配布物はフリーウェア使用許諾（`packaging/mac/resources/license.txt`）に従います。
ソースは学習目的で公開していますが、無断での再配布・販売はできません。

---

**Johan Plus Kei** — [Spotify](https://open.spotify.com/artist/30PV2gqUbDDwvuWtKaok0x) ・ [Apple Music](https://music.apple.com/us/artist/johan-plus-kei/519360150) ・ [X](https://x.com/johanpluskei) ・ [Instagram](https://www.instagram.com/johanpluskei) ・ [Learning labs](https://kazufumi01.github.io/)

## Support / 支援

ER Anatomy Lab is free. If it helps your mixing or your classes, you can support development with a one-time tip via [PayPal](https://paypal.me/johanpluskei). More ways to help: <https://kazufumi01.github.io/support/>

ER Anatomy Lab は無料です。ミックスや授業で役立ったら、[PayPal](https://paypal.me/johanpluskei) からの投げ銭で開発を支えていただけるとうれしいです。
