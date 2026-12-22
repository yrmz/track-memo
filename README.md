# Track Memo

Logic Pro向け、トラック別アレンジメモAUプラグイン。
各トラックに挿して、小節範囲ごとにアレンジのメモを残せます。音はそのまま通すだけです。

A per-track arrangement memo Audio Unit plug-in for Logic Pro.
Insert it on a track and leave notes per bar range. Audio passes through untouched.

## 特徴 / Features

- 小節範囲＋本文（改行OK）＋色タグ（要修正／アイデア／確認待ち／その他）
- doneチェック（グレー表示）、doneを隠すフィルター
- 再生位置の小節を表示し、その小節を含むメモをハイライト
- 上部ミニマップ（メモの帯＋再生位置）
- メモはプラグインの状態としてプロジェクトに保存
- **プラグイン画面を開いたままでもLogicのキーコマンドが効く**
  （テキスト編集中を除く。`Esc` で編集を抜けるとショートカットに戻ります）

## 動作環境 / Requirements

- macOS 11以降（Apple Silicon / Intel）
- Logic Pro（AU対応ホスト）

## インストール / Install

[Releases](https://github.com/yrmz/track-memo/releases) のインストーラー（.pkg）を実行してください。
プラグインは `/Library/Audio/Plug-Ins/Components` に入ります（管理者パスワードが必要です）。
Logicを開き直し、Audio FX > Audio Units > yarimizu > Track Memo から挿入できます。

インストーラーは未署名です。「開発元を確認できないため開けません」と出たら、
右クリック→「開く」、またはシステム設定→プライバシーとセキュリティ→「このまま開く」で開けます。
気になる場合はソースからビルドしてください（下記）。

The installer is unsigned. If macOS blocks it, right-click → Open, or use
System Settings → Privacy & Security → Open Anyway. Or build from source (below).

## ソースからビルド / Build from source

前提: Xcode、CMake、git

```bash
cmake -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

ビルド後、`Track Memo.component` が
`~/Library/Audio/Plug-Ins/Components/` に自動コピーされます。

配布用パッケージ（Universal Binary + .pkg）は `scripts/package.sh`、
手順の詳細は [DISTRIBUTION.md](DISTRIBUTION.md) を参照してください。

## 既知の制約 / Limitations

- Logicのタイムライン上に直接は描けません（プラグインウィンドウ内表示）
- プラグインから再生ヘッドの移動・再生開始はできません（位置を読むだけ）
- 全トラック横断の一覧は未実装（インスタンスごとに独立）

## ライセンス / License

AGPL-3.0（[LICENSE](LICENSE)）。JUCEフレームワークを使用しています。
