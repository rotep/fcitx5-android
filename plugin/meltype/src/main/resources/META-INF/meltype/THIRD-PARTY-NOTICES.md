# Meltype for Fcitx5 Android — third-party notices

These files are distributed together in `META-INF/meltype/`. Each component retains its own terms.
The upstream credits include notices for other configurations. The list below describes the Android build.
This Android build does not bundle Mozc-UT, mozc_server, or Zenzai.

## Plugin and host

- Meltype plugin, Mozc bridge and Meltype.Core including its C API — [GPL-3.0-or-later](LICENSE).
  Copyright (C) 2026 雪代 / Yukishiro and Meltype Contributors (Meltype).
  [Plugin source and build scripts](https://github.com/rotep/fcitx5-android/tree/meltype-v0.1.3) (a corresponding source archive will also be available on GitHub Releases)
  · [Meltype source](https://github.com/meltype/Meltype/tree/774bfc1e3e43623975ed8571d057e0b93af0158f).
- Fcitx5 Android (F-Droid, versionCode 112), including plugin-base and common — [LGPL-2.1-or-later](LICENSE.LGPL-2.1).
  Copyright 2021-2026 Fcitx5 for Android Contributors.
  Copyright (C) 2021-2023 Fcitx 5 for Android Contributors (plugin-base).
  The APK includes Android library code. The host supplies Fcitx5 Core, Utils and the shared C++ runtime.
  To replace the Android libraries, edit `lib/plugin-base` or `lib/common` in the matching source tree
  and rebuild the APK as described in the plugin README. Modification for personal use and reverse
  engineering to debug those modifications are permitted. These programs come without warranty.

## Runtime and native code

- .NET NativeAOT (linux-bionic-arm64) and System.IO.Hashing 11.0.1 — MIT,
  Copyright (c) .NET Foundation and Contributors. The [runtime notices](DOTNET-NOTICES.txt)
  include the MIT terms and xxHash (BSD-2-Clause, Copyright (C) 2012-2021 Yann Collet).
- [Native and layout notices](NATIVE-NOTICES.txt) contain the terms for nlohmann/json (MIT),
  benizara (MIT), Protocol Buffers and Google.Protobuf 3.36.2 (BSD-3-Clause),
  utf8_range (MIT) and zlib (Zlib).
- [Mozc](https://github.com/google/mozc/tree/a069a88d4cb5c011de0f9aebb6c149a1c808d904)
  24.11.oss — BSD-3-Clause. See [Mozc license and credits](MOZC_NOTICES.txt) for the
  engine, OSS dictionaries (including IPAdic, ICOT and Okinawa), libraries and data.
  Meltype.Core also uses Mozc protocol definitions and rules (Copyright 2010-2021, Google Inc.).
  The Android build sets API 26 in MODULE.bazel, adds bridge targets, exposes dataset_reader
  to the bridge and adds Meltype entries to the OSS dictionary build.
- Android NDK r28c and r29 runtime code, including libc++ and libc++abi linked into
  libmeltype_mozc.so — [LLVM notices and exceptions](LLVM-NOTICE.txt).

## [Apache License 2.0](LICENSE.Apache-2.0)

- Abseil C++ 20260107.1 (The Abseil Authors), linked with Mozc.
- Kotlin stdlib 2.4.21, kotlinx.serialization core and JSON 1.11.0,
  JetBrains annotations 13.0 (JetBrains and contributors).
- AboutLibraries Core Android 14.2.1 (Mike Penz and contributors).

The release build shrinks and optimizes JVM code with R8. The plugin does not patch
the source of these Apache-licensed dependencies.

## Android 版の辞書と配列

Meltype.Core は `dictionaries/words/*.txt` 88 件と `dictionaries/special/*.txt` 33 件を埋め込みます。
以下は上流の辞書ごとの出典と加工内容です。各機能の利用可否は環境によって異なります。

`mozc.data` には、OSS 辞書に加えて一部の語を収録します。
`native/mozc/make-meltype-dictionary.py` が words から既存の読みと表記の組を除きます。
さらに special の補正用ファイル 2 件（同スクリプトの `FIX_NAMES`）から語句を追加します。
異表記や短縮・誤記と指定された読みを除き、品詞とコストを付けます。
読みと表記が同じ場合は、コストが低い方を残して Mozc 形式に変換します。
加工後も各データの出典と利用条件を維持します。CC BY-SA 4.0 の派生辞書は同じ条件で提供します。
[記事別の出典と SKK の著作権表示](DICTIONARY-SOURCES.txt)も参照してください。

- かな配列 (月配列 U9・花配列・NICOLA・中指NICOLA・TRON 配列) の表 (`dictionaries/special/input-layouts.txt` のかなの配列のうち月配列 2-263 式を除く部分) と、ローマ字の表の AZIK (`dictionaries/special/romaji-azik.generated.txt`): [benizara](https://github.com/k-ayaki/benizara) の配列定義ファイルから取りました。MIT License (Copyright (c) 2018 綾木健一郎)

## 辞書

### 作品・配信者の名前 (dictionaries/words/wikipedia-*.txt)

各ファイルの冒頭に示した Wikipedia 各記事の投稿者によるデータを選別し、表記と読みの整理、読み・通称の補記、重複の除去、読み順への並べ替えを行いました。各記事の履歴から投稿者を確認できます。元のデータとこれらの分野辞書のライセンスは [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) です。プログラム本体のライセンスは GPL-3.0-or-later です。

`vrchat.txt` は BOOTH の対応商品でアバターの名称を照合して独自に作成した辞書です (GPL-3.0-or-later)。画像・商品説明・モデルは含みません。

`voice-synthesis.txt` のボカロP・ボカロ曲の節も、冒頭に示した Wikipedia の記事 (CC BY-SA 4.0) の投稿者によるデータから名前・曲名と読みを取り出し、並べ替えたものです。CC BY-SA 4.0 は GPLv3 と互換なので、GPL-3.0-or-later の語の辞書に含めています。

### 英訳の候補 (dictionaries/special/translations.generated.txt)

[JMdict](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project) (Japanese-Multilingual Dictionary) の英語版から、よく使う語 (ichi1・news1・spec1・spec2・gai1 の印が付いた語) の書き方・品詞・英訳の一部を `tools/make-translations.ts` で取り出して作りました。

- 著作権: Electronic Dictionary Research and Development Group (EDRDG)
- ライセンス: [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/)。EDRDG のライセンスの説明: https://www.edrdg.org/edrdg/licence.html
- この派生データ (dictionaries/special/translations.generated.txt) も CC BY-SA 4.0 です。Meltype のプログラム本体は GPL-3.0-or-later です。

### 読みの一覧 (dictionaries/special/readings.generated.txt)

英語と日本語の区切りで、ローマ字の読みがよく使う語になるかを調べるのに使います。JMdict のよく使う語 (同じ印) の読みと活用の種類を `tools/make-readings.ts` で取り出して作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

### よく使う語でない語の読みの一覧 (dictionaries/special/readings-rare.generated.txt)

日本語と英語の区切りを決めるときに、日本語の語として読むのに使います。JMdict のよく使う語の印が無い語の、ひらがなで 3 文字以上の読み (3〜4 文字は古語・廃語などを除く) と活用の種類を `tools/make-readings.ts` で取り出して作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

### カタカナで書く語の読みの一覧 (dictionaries/special/katakana.generated.txt)

日英の区切りで、よく使う語の読みに無いカタカナ語 (ホスティング) を日本語の語として読むのに使います。JMdict のカタカナだけの読みを `tools/make-katakana.ts` で取り出して作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

### 英字で書く語の候補 (dictionaries/words/loanwords.generated.txt)

リナックス → Linux のように、カタカナで打った語の候補に英字の書き方を出すのに使います。JMdict の英字で書く語 (Ｌｉｎｕｘ、ＧＨＱ) の書き方とカタカナの読みを `tools/make-loanwords.ts` で取り出して作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

### 略語と正式名の辞書 (dictionaries/words/abbreviations.generated.txt)

NATO(北大西洋条約機構) のように、英字の略語と日本語の正式名を括弧で添えた候補を出すのに使います。JMdict の英字の略語の見出し (ＮＡＴＯ) と、その略語を英訳に持つ正式名の見出し (北大西洋条約機構) の書き方と読みを `tools/make-abbreviations.ts` で取り出して作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

### 英単語のカタカナ表記 (dictionaries/special/katakana-spellings.generated.txt)

export → エクスポート のように、英語として打った語の変換の候補にカタカナ表記を出すのに使います。JMdict のカタカナ語の英訳から括弧の説明を外し、よく使う英単語 1 語になるものを `tools/make-katakana-spellings.ts` で取り出して作りました。英訳が一致しただけの別語を減らすため、[CMUdict](https://github.com/cmusphinx/cmudict) の発音とカタカナの子音の並びが一致する組だけを残しています。CMUdict は生成時の照合にだけ使い、実行時には使いません。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。

CMUdict の LICENSE の全文:

```
Copyright (C) 1993-2015 Carnegie Mellon University. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
   The contents of this file are deemed to be source code.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in
   the documentation and/or other materials provided with the
   distribution.

This work was supported in part by funding from the Defense Advanced
Research Projects Agency, the Office of Naval Research and the National
Science Foundation of the United States of America, and by member
companies of the Carnegie Mellon Sphinx Speech Consortium. We acknowledge
the contributions of many volunteers to the expansion and improvement of
this dictionary.

THIS SOFTWARE IS PROVIDED BY CARNEGIE MELLON UNIVERSITY ``AS IS'' AND
ANY EXPRESSED OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL CARNEGIE MELLON UNIVERSITY
NOR ITS EMPLOYEES BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

### 候補の意味 (dictionaries/special/meanings.generated.txt)

変換中に選んでいる候補の日本語の意味を出すのに使います。[ウィクショナリー日本語版](https://ja.wiktionary.org/) の記事から [kaikki.org](https://kaikki.org/jawiktionary/) (wiktextract、Tatu Ylonen) が取り出したデータを元に、英訳の候補と同じよく使う語の意味の最初の文を `tools/make-meanings.ts` で取り出して作りました (長い文は途中で切っています)。

- 著作権: ウィクショナリーの執筆者 (各記事の履歴を参照)
- ライセンス: [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/)
- この派生データ (dictionaries/special/meanings.generated.txt) も CC BY-SA 4.0 です。

### よく使う英単語 (dictionaries/special/english-words.generated.txt)

英単語の判定に使います。[SCOWL](http://wordlist.aspell.net/) (Spell Checker Oriented Word Lists、2020.12.07) の大きさ 80 までの english / american の語のうち、小文字の英字だけの語を `tools/make-english-words.ts` で取り出して作りました (大きさ 40 からは一部の語だけ)。SCOWL の Copyright ファイルの全文:

```
The collective work is Copyright 2000-2018 by Kevin Atkinson as well
as any of the copyrights mentioned below:

  Copyright 2000-2018 by Kevin Atkinson

  Permission to use, copy, modify, distribute and sell these word
  lists, the associated scripts, the output created from the scripts,
  and its documentation for any purpose is hereby granted without fee,
  provided that the above copyright notice appears in all copies and
  that both that copyright notice and this permission notice appear in
  supporting documentation. Kevin Atkinson makes no representations
  about the suitability of this array for any purpose. It is provided
  "as is" without express or implied warranty.

Alan Beale <biljir@pobox.com> also deserves special credit as he has,
in addition to providing the 12Dicts package and being a major
contributor to the ENABLE word list, given me an incredible amount of
feedback and created a number of special lists (those found in the
Supplement) in order to help improve the overall quality of SCOWL.

The 10 level includes the 1000 most common English words (according to
the Moby (TM) Words II [MWords] package), a subset of the 1000 most
common words on the Internet (again, according to Moby Words II), and
frequently class 16 from Brian Kelk's "UK English Wordlist
with Frequency Classification".

The MWords package was explicitly placed in the public domain:

    The Moby lexicon project is complete and has
    been place into the public domain. Use, sell,
    rework, excerpt and use in any way on any platform.

    Placing this material on internal or public servers is
    also encouraged. The compiler is not aware of any
    export restrictions so freely distribute world-wide.

    You can verify the public domain status by contacting

    Grady Ward
    3449 Martha Ct.
    Arcata, CA  95521-4884

    grady@netcom.com
    grady@northcoast.com

The "UK English Wordlist With Frequency Classification" is also in the
Public Domain:

  Date: Sat, 08 Jul 2000 20:27:21 +0100
  From: Brian Kelk <Brian.Kelk@cl.cam.ac.uk>

  > I was wondering what the copyright status of your "UK English
  > Wordlist With Frequency Classification" word list as it seems to
  > be lacking any copyright notice.

  There were many many sources in total, but any text marked
  "copyright" was avoided. Locally-written documentation was one
  source. An earlier version of the list resided in a filespace called
  PUBLIC on the University mainframe, because it was considered public
  domain.

  Date: Tue, 11 Jul 2000 19:31:34 +0100

  > So are you saying your word list is also in the public domain?

  That is the intention.

The 20 level includes frequency classes 7-15 from Brian's word list.

The 35 level includes frequency classes 2-6 and words appearing in at
least 11 of 12 dictionaries as indicated in the 12Dicts package.  All
words from the 12Dicts package have had likely inflections added via
my inflection database.

The 12Dicts package and Supplement is in the Public Domain.

The WordNet database, which was used in the creation of the
Inflections database, is under the following copyright:

  This software and database is being provided to you, the LICENSEE,
  by Princeton University under the following license.  By obtaining,
  using and/or copying this software and database, you agree that you
  have read, understood, and will comply with these terms and
  conditions.:

  Permission to use, copy, modify and distribute this software and
  database and its documentation for any purpose and without fee or
  royalty is hereby granted, provided that you agree to comply with
  the following copyright notice and statements, including the
  disclaimer, and that the same appear on ALL copies of the software,
  database and documentation, including modifications that you make
  for internal use or for distribution.

  WordNet 1.6 Copyright 1997 by Princeton University.  All rights
  reserved.

  THIS SOFTWARE AND DATABASE IS PROVIDED "AS IS" AND PRINCETON
  UNIVERSITY MAKES NO REPRESENTATIONS OR WARRANTIES, EXPRESS OR
  IMPLIED.  BY WAY OF EXAMPLE, BUT NOT LIMITATION, PRINCETON
  UNIVERSITY MAKES NO REPRESENTATIONS OR WARRANTIES OF MERCHANT-
  ABILITY OR FITNESS FOR ANY PARTICULAR PURPOSE OR THAT THE USE OF THE
  LICENSED SOFTWARE, DATABASE OR DOCUMENTATION WILL NOT INFRINGE ANY
  THIRD PARTY PATENTS, COPYRIGHTS, TRADEMARKS OR OTHER RIGHTS.

  The name of Princeton University or Princeton may not be used in
  advertising or publicity pertaining to distribution of the software
  and/or database.  Title to copyright in this software, database and
  any associated documentation shall at all times remain with
  Princeton University and LICENSEE agrees to preserve same.

The 40 level includes words from Alan's 3esl list found in version 4.0
of his 12dicts package.  Like his other stuff the 3esl list is also in the
public domain.

The 50 level includes Brian's frequency class 1, words appearing
in at least 5 of 12 of the dictionaries as indicated in the 12Dicts
package, and uppercase words in at least 4 of the previous 12
dictionaries.  A decent number of proper names is also included: The
top 1000 male, female, and Last names from the 1990 Census report; a
list of names sent to me by Alan Beale; and a few names that I added
myself.  Finally a small list of abbreviations not commonly found in
other word lists is included.

The name files form the Census report is a government document which I
don't think can be copyrighted.

The file special-jargon.50 uses common.lst and word.lst from the
"Unofficial Jargon File Word Lists" which is derived from "The Jargon
File".  All of which is in the Public Domain.  This file also contain
a few extra UNIX terms which are found in the file "unix-terms" in the
special/ directory.

The 55 level includes words from Alan's 2of4brif list found in version
4.0 of his 12dicts package.  Like his other stuff the 2of4brif is also
in the public domain.

The 60 level includes all words appearing in at least 2 of the 12
dictionaries as indicated by the 12Dicts package.

The 70 level includes Brian's frequency class 0 and the 74,550 common
dictionary words from the MWords package.  The common dictionary words,
like those from the 12Dicts package, have had all likely inflections
added.  The 70 level also included the 5desk list from version 4.0 of
the 12Dics package which is in the public domain.

The 80 level includes the ENABLE word list, all the lists in the
ENABLE supplement package (except for ABLE), the "UK Advanced Cryptics
Dictionary" (UKACD), the list of signature words from the YAWL package,
and the 10,196 places list from the MWords package.

The ENABLE package, mainted by M\Cooper <thegrendel@theriver.com>,
is in the Public Domain:

  The ENABLE master word list, WORD.LST, is herewith formally released
  into the Public Domain. Anyone is free to use it or distribute it in
  any manner they see fit. No fee or registration is required for its
  use nor are "contributions" solicited (if you feel you absolutely
  must contribute something for your own peace of mind, the authors of
  the ENABLE list ask that you make a donation on their behalf to your
  favorite charity). This word list is our gift to the Scrabble
  community, as an alternate to "official" word lists. Game designers
  may feel free to incorporate the WORD.LST into their games. Please
  mention the source and credit us as originators of the list. Note
  that if you, as a game designer, use the WORD.LST in your product,
  you may still copyright and protect your product, but you may *not*
  legally copyright or in any way restrict redistribution of the
  WORD.LST portion of your product. This *may* under law restrict your
  rights to restrict your users' rights, but that is only fair.

UKACD, by J Ross Beresford <ross@bryson.demon.co.uk>, is under the
following copyright:

  Copyright (c) J Ross Beresford 1993-1999. All Rights Reserved.

  The following restriction is placed on the use of this publication:
  if The UK Advanced Cryptics Dictionary is used in a software package
  or redistributed in any form, the copyright notice must be
  prominently displayed and the text of this document must be included
  verbatim.

  There are no other restrictions: I would like to see the list
  distributed as widely as possible.

The 95 level includes the 354,984 single words, 256,772 compound
words, 4,946 female names and the 3,897 male names, and 21,986 names
from the MWords package, ABLE.LST from the ENABLE Supplement, and some
additional words found in my part-of-speech database that were not
found anywhere else.

Accent information was taken from UKACD.

The VarCon package was used to create the American, British, Canadian,
and Australian word list.  It is under the following copyright:

  Copyright 2000-2016 by Kevin Atkinson

  Permission to use, copy, modify, distribute and sell this array, the
  associated software, and its documentation for any purpose is hereby
  granted without fee, provided that the above copyright notice appears
  in all copies and that both that copyright notice and this permission
  notice appear in supporting documentation. Kevin Atkinson makes no
  representations about the suitability of this array for any
  purpose. It is provided "as is" without express or implied warranty.

  Copyright 2016 by Benjamin Titze

  Permission to use, copy, modify, distribute and sell this array, the
  associated software, and its documentation for any purpose is hereby
  granted without fee, provided that the above copyright notice appears
  in all copies and that both that copyright notice and this permission
  notice appear in supporting documentation. Benjamin Titze makes no
  representations about the suitability of this array for any
  purpose. It is provided "as is" without express or implied warranty.

  Since the original words lists come from the Ispell distribution:

  Copyright 1993, Geoff Kuenning, Granada Hills, CA
  All rights reserved.

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions
  are met:

  1. Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.
  2. Redistributions in binary form must reproduce the above copyright
     notice, this list of conditions and the following disclaimer in the
     documentation and/or other materials provided with the distribution.
  3. All modifications to the source code must be clearly marked as
     such.  Binary redistributions based on modified source code
     must be clearly marked as modified versions in the documentation
     and/or other materials provided with the distribution.
  (clause 4 removed with permission from Geoff Kuenning)
  5. The name of Geoff Kuenning may not be used to endorse or promote
     products derived from this software without specific prior
     written permission.

  THIS SOFTWARE IS PROVIDED BY GEOFF KUENNING AND CONTRIBUTORS ``AS IS'' AND
  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED.  IN NO EVENT SHALL GEOFF KUENNING OR CONTRIBUTORS BE LIABLE
  FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
  OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
  HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
  LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
  OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
  SUCH DAMAGE.
```

### 絵文字の辞書 (dictionaries/special/emoji-cldr.generated.txt)

Unicode CLDR の絵文字の日本語の名前・キーワード (common/annotations/ja.xml, common/annotationsDerived/ja.xml) から、読みを付けて作りました。Unicode License v3 (SPDX: Unicode-3.0) です。

```
UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder.

SPDX-License-Identifier: Unicode-3.0
```

### 通貨の換算に使うレート (dictionaries/special/exchange-rates.generated.txt)

欧州中央銀行 (European Central Bank) が公開している参照レート (https://www.ecb.europa.eu/stats/eurofxref/eurofxref-daily.xml) を、`tools/make-exchange-rates.ts` で取り出して作りました。ECB のウェブサイトの情報は、正確に載せ、ECB を出典として書けば自由に使えます (https://www.ecb.europa.eu/home/disclaimer/html/index.en.html の「Copyright」)。値は変えずに載せています。

- 出典: European Central Bank

### 上場会社の証券コードと社名 (dictionaries/special/stock-codes.generated.txt)

証券コード (5253) から社名 (カバー(株)) を出すのに使います。金融庁 [EDINET](https://disclosure2.edinet-fsa.go.jp/) の EDINET コードリスト (https://disclosure2dl.edinet-fsa.go.jp/searchdocument/codelist/Edinetcode.zip) を、`tools/make-stock-codes.ts` で加工して作りました (上場している提出者の数字だけの証券コードを 4 桁にし、社名の英数字を半角に、株式会社を (株) にした)。[公共データ利用規約 (第1.0版)](https://www.digital.go.jp/resources/open_data/public_data_license_v1.0) (CC BY 4.0 と互換) で使います。

- 出典: EDINET (https://disclosure2dl.edinet-fsa.go.jp/searchdocument/codelist/Edinetcode.zip)、公共データ利用規約 (第1.0版)。EDINET のコードリストをもとに Meltype が作成

### 漢字の構成要素 (dictionaries/special/kanji-parts.generated.txt)

部首の呼び名から漢字を探すのに使います。[KRADFILE](https://www.edrdg.org/krad/kradinf.html) (漢字の構成要素) と [KANJIDIC2](https://www.edrdg.org/wiki/index.php/KANJIDIC_Project) (使われる頻度・画数) から `tools/make-kanji-parts.ts` で作りました。著作権・ライセンスは英訳の候補と同じ (EDRDG、CC BY-SA 4.0) で、この派生データも CC BY-SA 4.0 です。KRADFILE の著作権: Copyright 2001/2007 Michael Raine, James Breen and the Electronic Dictionary Research & Development Group。

### 国名の語 (dictionaries/words/countries.generated.txt)

かなに割れる国名 (Bermuda → Bermuだ) を英語にするのに使います。[Unicode CLDR](https://github.com/unicode-org/cldr) の `common/main/en.xml` の国・地域名を `tools/make-countries.ts` で語に分けて作りました。著作権・ライセンスは絵文字の辞書と同じ (Unicode, Inc.、Unicode License v3) です。

### 助数詞の読みの一覧 (dictionaries/special/counters.generated.txt)

日英の区切りで、数字の直後の読み (30pungo の ぷん) を日本語の語として読むのに使います。[Mozc](https://github.com/google/mozc) の辞書 (`src/data/dictionary_oss`) の、品詞が助数詞で表記に漢字を含む語の読みを `tools/make-counters.ts` で取り出して作りました。Mozc の辞書は IPAdic (mecab-ipadic-2.7.0-20070801) をもとにしており、Google が足した語は Mozc と同じ BSD-3-Clause (Copyright Google Inc.) です。IPAdic のライセンスは次のとおりです。

```
Copyright 2000, 2001, 2002, 2003 Nara Institute of Science
and Technology.  All Rights Reserved.

Use, reproduction, and distribution of this software is permitted.
Any copy of this software, whether in its original form or modified,
must include both the above copyright notice and the following
paragraphs.

Nara Institute of Science and Technology (NAIST),
the copyright holders, disclaims all warranties with regard to this
software, including all implied warranties of merchantability and
fitness, in no event shall NAIST be liable for
any special, indirect or consequential damages or any damages
whatsoever resulting from loss of use, data or profits, whether in an
action of contract, negligence or other tortuous action, arising out
of or in connection with the use or performance of this software.

A large portion of the dictionary entries
originate from ICOT Free Software.  The following conditions for ICOT
Free Software applies to the current dictionary as well.

Each User may also freely distribute the Program, whether in its
original form or modified, to any third party or parties, PROVIDED
that the provisions of Section 3 ("NO WARRANTY") will ALWAYS appear
on, or be attached to, the Program, which is distributed substantially
in the same form as set out herein and that such intended
distribution, if actually made, will neither violate or otherwise
contravene any of the laws and regulations of the countries having
jurisdiction over the User or the intended distribution itself.

NO WARRANTY

The program was produced on an experimental basis in the course of the
research and development conducted during the project and is provided
to users as so produced on an experimental basis.  Accordingly, the
program is provided without any warranty whatsoever, whether express,
implied, statutory or otherwise.  The term "warranty" used herein
includes, but is not limited to, any warranty of the quality,
performance, merchantability and fitness for a particular purpose of
the program and the nonexistence of any infringement or violation of
any right of any third party.

Each user of the program will agree and understand, and be deemed to
have agreed and understood, that there is no warranty whatsoever for
the program and, accordingly, the entire risk arising from or
otherwise connected with the program is assumed by the user.

Therefore, neither ICOT, the copyright holder, or any other
organization that participated in or was otherwise related to the
development of the program and their respective officials, directors,
officers and other employees shall be held liable for any and all
damages, including, without limitation, general, special, incidental
and consequential damages, arising out of or otherwise in connection
with the use or inability to use the program or any product, material
or result produced or otherwise obtained by using the program,
regardless of whether they have been advised of, or otherwise had
knowledge of, the possibility of such damages at any time during the
project or thereafter.  Each user will be deemed to have agreed to the
foregoing by his or her commencement of use of the program.  The term
"use" as used herein includes, but is not limited to, the use,
modification, copying and distribution of the program and the
production of secondary products from the program.

In the case where the program, whether in its original form or
modified, was distributed or delivered to or received by a user from
any person, organization or entity other than ICOT, unless it makes or
grants independently of ICOT any specific warranty to the user in
writing, such person, organization or entity, will also be exempted
from and not be held liable to the user for any such damages as noted
above as far as the program is concerned.
```

### 外部の辞書から作った分野の辞書 (*.generated.txt)

変換の候補に専門用語・固有名詞を足すのに使います。`tools/make-external-dictionaries.py` で、元の辞書から読みと表記を取り出し、読みで 1 行にまとめ、かなだけで書く語とよく使う語の読みを除いて作りました。

| ファイル | 元データ | 著作権 | ライセンス |
| --- | --- | --- | --- |
| `medical.generated.txt` | [JMED-DICT-mini](https://sociocom.naist.jp/jmed-dict/) ver 1.1.2 (病名・医薬品・部位の各データの上位 10,000 行) | 奈良先端科学技術大学院大学 ソーシャル・コンピューティング研究室 | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `it.generated.txt` | [IDiME](https://github.com/ssvp003/IDiME) (情報処理学会 情報入試委員会「情報科全教科書用語リスト 第2版」をもとにしたもの) | ssvp003、情報処理学会 情報入試委員会 | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)。この派生データも CC BY-SA 4.0 |
| `stations.generated.txt` | [SKK 辞書](https://github.com/skk-dev/dict) SKK-JISYO.station | MITA Yuusuke、SKK Development Team | GPL-2.0-or-later (Meltype では GPL-3.0-or-later で使う) |
| `propernouns.generated.txt` | SKK 辞書 SKK-JISYO.propernoun | MITA Yuusuke、SKK Development Team | GPL-2.0-or-later (同上) |
| `person-names.generated.txt` | SKK 辞書 SKK-JISYO.jinmei・SKK-JISYO.fullname | Wnn Consortium、SKK Development Team、Akie Kaidoh | GPL-2.0-or-later (同上) |
| `laws.generated.txt` | [e-Gov 法令検索](https://laws.e-gov.go.jp/) の法令 API の、今ある法律の題名と読み | デジタル庁 | [公共データ利用規約 (第1.0版)](https://www.digital.go.jp/resources/open_data/public_data_license_v1.0) (CC BY 4.0 と互換)。出典: e-Gov 法令検索。題名と読みを取り出して加工した |

上表の辞書では、Mozc が読みから出せる語を除いています。

### 日本人の姓・名の読み (dictionaries/special/names.generated.txt)

[SKK 辞書](https://github.com/skk-dev/dict) の SKK-JISYO.jinmei から、送り仮名のない語の読みを抽出しました。
`tools/make-names.ts` で加工し、日英の判定に使います。
著作権者は Wnn Consortium と SKK Development Team です。
元データは GPL-2.0-or-later で、Meltype では GPL-3.0-or-later で使います。

### 化学物質の一覧 (dictionaries/special/chemical-compounds.txt)

日本語名・化学式・出典の URL を Meltype のために作成しました。出典は、物質の同定に [PubChem](https://pubchem.ncbi.nlm.nih.gov/) の CID のページ、PubChem に CID が無い物質は [Wikidata](https://www.wikidata.org/) の項目のページです。高分子・混合物など単一の物質でない名前は、その種類を表す Wikidata の項目を出典にしています。出典の照合には Wikidata の日本語・英語のラベルと[日本語版 Wikipedia](https://ja.wikipedia.org/) の記事名を使いました。

- PubChem のデータは、米国国立衛生研究所 (NIH) の PubChem から取得しました。利用条件: https://pubchem.ncbi.nlm.nih.gov/docs/legal-notices
- Wikidata のデータは CC0 1.0 です。https://www.wikidata.org/wiki/Wikidata:Licensing
- 日本語版 Wikipedia の記事名は出典の照合にだけ使い、記事の本文は含みません。Wikipedia の文章は CC BY-SA 4.0 と GFDL で提供されています。https://ja.wikipedia.org/wiki/Wikipedia:著作権

### 国家資格・国家試験の一覧 (dictionaries/words/wikipedia-qualifications.txt)

以下に示す記事の国家試験の一覧セクションの投稿者による試験名一覧データに、選別、読みの補記、略称など表記の追加、並べ替えを行いました。
また、一部、独自に最新の国家試験などを追加しました。
記事の変更履歴から投稿者を確認できます。元のデータ及び当該ファイル、当該ファイルに含まれる辞書データのライセンスはMeltype Contributorsが追加した部分を含め、[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)です。

参照した記事

- [https://ja.wikipedia.org/w/index.php?title=国家試験&oldid=110920612#国家試験の一覧](https://ja.wikipedia.org/w/index.php?title=国家試験&oldid=110920612#国家試験の一覧) 2026年12月25日時点

ライセンス

- [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

これらは、当該ファイルの冒頭にも、簡略化して示されています。

### 鉄道路線・事業体・運転系統 (dictionaries/words/railways.generated.txt)

[Wikidata](https://www.wikidata.org/) の日本の鉄道に関する項目から、日本語のラベルと仮名表記を抽出しました。
歴史的仮名遣い、略称とみられる読み、表記と合わない読み、かなだけの語を除きました。
一般的な読みや Mozc で変換できる語も除きました。
元データは [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) です。

### そのほかの辞書

`dictionaries/` の辞書 (日本語・英語の単語、固有名詞、同音異義語の候補、文脈の手がかり) は Meltype のために作成したもので、
Meltype 本体と同じライセンス (GPL-3.0-or-later) です。
固有名詞の辞書に含まれる製品名・会社名は各社の商標です。
