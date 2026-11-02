# inputstream.edcb addon for KODI

## 概要
**inputstream.edcb** はKODIのPVRアドオン **pvr.edcb** 専用の入力ストリームアドオンです。
TV録画サーバーEDCB環境におけるTVストリームの入力処理をKODIの代りに行います。

> [!NOTE]
> 現在はライブ視聴のみ対応。

## 出来ること
 - TV放送（地デジやBS/CS）に特化することで対象処理の軽量化や映像の乱れを解消。
 - ARIB字幕を表示。
 - デュアルモノラル（二重音声）を正常に再生。
 - 不要なサービスのフィルタリング。

## 使い方
KODIにインストールするだけで、pvr.edcbが自動で呼び出します。

## 設定項目
### 基本
| 項目 | 機能 |
----|----
| フィルタ処理を有効化 | 有効化することでデュアルモノラルに対応します。 |
| ARIB字幕処理を有効化 | 有効化することでARIB字幕をデコードします。 |

## 使用ライブラリ
 - **libavcodec libavformat libavutil** 入力ストリームのデータ処理全般。
 - [tsreadex](https://github.com/xtne6f/tsreadex) ストリームのフィルタ処理。
 - [libaribcaption](https://github.com/xqq/libaribcaption) ARIB字幕のデコード処理。
