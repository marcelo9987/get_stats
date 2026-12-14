[//]: # (    SPDX-License-Identifier: GPL-3.0-or-later
)
[//]: # (    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.)

# get_stats

[![standard-readme compliant](https://img.shields.io/badge/readme%20style-standard-brightgreen.svg?style=flat-square)](https://github.com/RichardLitt/standard-readme)
[![REUSE status](https://api.reuse.software/badge/git.fsfe.org/marcelo.fm/get_stats/)](https://api.reuse.software/info/git.fsfe.org/marcelo.fm/get_stats/)

A tool for generating statistics from the FSFE website's news and events content.


## Table of Contents

- [get_stats](#get_stats)
    - [Table of Contents](#table-of-contents)
    - [Build](#build)
    - [Usage](#usage)
        - [Options](#options)
    - [Contributing](#contributing)
    - [External libraries and dependencies](#external-libraries-and-dependencies)


## Build

In order to build the tool, you need to install gcc, cmake and libxml2 running:

debian and derivatives:
```sh
sudo apt install gcc cmake libxml2-dev
```
arch:
```sh
sudo pacman -Sy gcc cmake libxml2
```
then run:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target get_stats
```

## Usage

To use it, just give it execution rights by using the command ```chmod +x get_stats```
and then run it with your options. -g dimension1... is needed, and if not -E and/or -N are detected, both news and events are printed.

### Options
-d DIR: the fsfe-website folder, the one containing `fsfe.org/` (default: the current directory; the trailing / is optional)

-b yyyy-mm-dd: date to start counting (default: 1985-01-01)

-e yyyy-mm-dd: date to stop counting (default: December 31st of next year, taken from the system clock)

`START_*`/`END_*` values in `config.ini` replace these defaults; `-b`/`-e` override both.

-E : Scan events

-N: Scan news

note: for scanning both, you can use -E -N or -EN

-g DIM[,DIM...]: dimensions to group by, in order. A report is printed for each scanned content type:
- events: `year`, `series`, `tag`, `country`, `city`
- news: `year`, `tag`, `author`

Dimensions that a content type does not have are skipped for it, so `-g year,series,tag,author`
groups events by year/series/tag and news by year/tag/author. Translations of the same news item
or event are counted once.

Items that lack a value for a dimension (e.g. old event files without `<series>`, `<country>` or
`<city>`) are still counted, in a group named after the missing field: `no year`, `no series`,
`no country`, `no city`, `no author`, and `untagged` for items without tags. These groups are
listed last at each level. News without an author are counted under `FSFE Team`.

`config.ini` may optionally define `NEWS_TAGS` as a comma-separated allowlist, for example:

```ini
NEWS_TAGS=newsletter,community,podcast,press_release,news
```

When `NEWS_TAGS` is set and the report groups news by `tag`, those tags keep their names and all
other news tags are grouped as `other tags`. If the setting is omitted or empty, all news tags are
shown individually.

Note that if, for example, you use `-g year,series`, year/series will be printed, but
`-g series,year` will print series/year. The order of the dimensions matters and allows for more specific grouping.

-s, --series-file FILE: series whose events are counted once per edition (default: `groups.xml` in the
working directory). See the example `groups.xml`:

```xml
<serieset>
    <series>sfscon</series>
</serieset>
```

Names are written without the year and compared case-insensitively, so `sfscon` groups the
sessions of `sfscon-2025` and `sfscon-2026` as one event per edition, showing how many sessions it had:

```text
2026: 14 events (46 sessions)
    bonn-meeting-2026: 12 events
    sfscon-2026: 1 event (34 sessions)
```

Series not in the file are counted event by event. If the file does not exist, every event is
counted individually; if it is not a valid `<serieset>` XML document, the program stops with an error.

-v: Display more debug information

-h: Access the help menu

-V: Check the program version

The tool NEEDS the -g flag to function and will refuse to run without it. It also refuses to run if the
-d folder (by default the current directory) has no `fsfe.org/` folder inside.

## Contributing
All issues, suggestions and upgrades are welcome. The moderation rules are the same as FSFE's [code of conduct](https://fsfe.org/about/codeofconduct).

## External libraries and dependencies
This tools uses the C standard library, thanks, [GNU](https://www.gnu.org/software/libc/). <br>
It also uses the REUSE tool to check license compliance. Many thanks to the REUSE developers and to the FSFE for developing the tool and hosting its service.<br>
LibXML is also used, thanks to the [GNOME](https://www.gnome.org/) project for developing it and making it free as in freedom.<br>
Muito obrigado, Vitor Lobo, for posting a guide to logging in C, which was very helpful to me. The guide can be found at [this link](https://dev.to/scovl/creating-a-robust-logging-system-in-c-2fg6).<br>
This library also uses for reading the configuration file the Config file parser wroten by Greg Kennedy, a thousand thanks to him for making it and releasing it to public domain.<br>
Lastly, this library uses the [CUnit](http://cunit.sourceforge.net/) library for unit testing, thanks to the developers of CUnit for making it and releasing it to public domain.<br>
Valgrind has been used to check for memory leaks and errors, thanks to the [Valgrind developers](https://valgrind.org/info/developers.html) for developing it and making it free software. 
Without Valgrind, developing software in C would be way more difficult.<br>
