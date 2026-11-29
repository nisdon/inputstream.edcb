# inputstream.edcb addon for KODI

## 概要
**inputstream.edcb** はKODIのPVRアドオン **pvr.edcb** 専用の入力ストリームアドオンです。  
**pvr.edcb** の入力処理をKODIの代りに行います。

## 出来ること
 - TV放送（地デジやBS/CS）に特化することで対象処理の軽量化や映像の乱れを解消。
 - ARIB字幕を表示。
 - デュアルモノラル（二重音声）を再生。
 - 不要なサービスをフィルタリング。

## 使い方
KODIにインストールするだけで **pvr.edcb** が呼び出します。

## 設定項目
### 基本
| 項目 | 機能 |
----|----
| フィルタ処理を有効化 | 有効化することでデュアルモノラルに対応します。 |
| ARIB字幕処理を有効化 | 有効化することでARIB字幕をデコードします。 |

## 主な外部ライブラリおよびプログラムコード
 - **libavcodec libavformat libavutil** 入力ストリームのデータ処理全般。
 - **EDCB/Common** EDCBとのコマンド通信処理。
 - [tsreadex](https://github.com/xtne6f/tsreadex) ストリームのフィルタ処理。
 - [libaribcaption](https://github.com/xqq/libaribcaption) ARIB字幕のデコード処理。
