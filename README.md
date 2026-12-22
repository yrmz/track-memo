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

インストーラーは配布していません。ソースからビルドしてください。
前提: Xcode、CMake、git

```bash
git clone https://github.com/yrmz/track-memo.git
cd track-memo
cmake -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

ビルド後、`Track Memo.component` が
`~/Library/Audio/Plug-Ins/Components/` に自動コピーされます。
Logicを開き直し、Audio FX > Audio Units > track-memo > Track Memo から挿入できます。

No installer is provided; build from source with the commands above, then
reopen Logic and insert it from Audio FX > Audio Units > track-memo > Track Memo.

配布用パッケージ（Universal Binary + 未署名 .pkg）を作りたい場合は
`scripts/package.sh`、手順の詳細は [DISTRIBUTION.md](DISTRIBUTION.md) を参照してください。

## 既知の制約 / Limitations

- Logicのタイムライン上に直接は描けません（プラグインウィンドウ内表示）
- プラグインから再生ヘッドの移動・再生開始はできません（位置を読むだけ）
- 全トラック横断の一覧は未実装（インスタンスごとに独立）

## ライセンス / License

AGPL-3.0（[LICENSE](LICENSE)）。JUCEフレームワークを使用しています。
