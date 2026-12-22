# 無料配布の手順メモ

## ライセンスの選択（どちらか）

1. **AGPLv3でソース公開**（GitHub公開が自然）
   - JUCEのAGPLv3条件で無料配布できる
   - ソースを公開し、改変版も同じライセンスになる
2. **JUCE Starterティア（無料・クローズド）**
   - 年間収益2万ドルまで無料で商用配布可、ソース非公開OK
   - 収益が超えたらIndie（月$40）に移行

無料配布ならどちらでも費用はかからない。信頼感と「自分でビルドもできる」点で
AGPLv3 + GitHub Releases が無難。

## Apple署名・公証（実質の固定費）

- Apple Developer Program: 年99ドル
- Developer ID Application / Installer 証明書を作成
- 公証用に notarytool のキーチェーンプロファイルを作成:
  `xcrun notarytool store-credentials <profile> --apple-id <id> --team-id <team>`
- 署名・公証なしだと、他の人のMacでGatekeeperに止められる
  （右クリック→開く、や quarantine 属性削除の案内が必要になり、離脱が増える）

## パッケージング

```bash
DEVELOPER_ID_APPLICATION="Developer ID Application: Name (TEAMID)" \
DEVELOPER_ID_INSTALLER="Developer ID Installer: Name (TEAMID)" \
NOTARY_PROFILE=<profile> \
bash scripts/package.sh
```

- Universal Binary（arm64 + x86_64）、macOS 11以降
- `dist/TrackMemo-<version>.pkg` ができる
  （/Library/Audio/Plug-Ins/Components にインストール）

## リリース前チェック

- [ ] プロジェクト保存→再オープンでメモが残る
- [ ] Logic以外のAUホスト（GarageBand等）で開ける
- [ ] Intel Mac / 古いmacOSでの動作（手元になければベータ配布で確認）
- [ ] READMEにインストール方法・使い方・既知の制約
- [ ] バージョン番号（CMakeLists.txt と package.sh の VERSION を揃える）
- [ ] スクリーンショット

## 配布先の候補

- GitHub Releases（AGPLの場合の本拠地）
- note / X での告知
- KVR Audio / Plugin Boutique 等のフリー配布掲載
