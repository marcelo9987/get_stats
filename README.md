[//]: # (    SPDX-License-Identifier: GPL-3.0-or-later
)
[//]: # (    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.)

# get_stats

[![standard-readme compliant](https://img.shields.io/badge/readme%20style-standard-brightgreen.svg?style=flat-square)](https://github.com/RichardLitt/standard-readme)
[![REUSE status](https://api.reuse.software/badge/git.fsfe.org/marcelo.fm/get_stats/)](https://api.reuse.software/info/git.fsfe.org/marcelo.fm/get_stats/)

A tool for generating statistics by language and date of the articles and news published between two dates.

IMPORTANT: EXPECT Licenses to change next version! the change will be mostly between GPL-3.0-or-later and AGPL-3.0-or-later,
the texts on the notices are not final yet, as right now they are not as well defined as I would like them to be. 
The code is already licensed under GPL and AGPL, but the notices are not final yet.


## Table of Contents

- [get_stats](#get_stats)
    - [Table of Contents](#table-of-contents)
    - [Build](#build)
    - [Usage](#usage)
        - [Options](#options)
    - [Contributing](#contributing)


## Build

In order to build the tool, you need to install gcc and run:
```sh
gcc main.c  languages.h arguments.h languages.c arguments.c statistics.h statistics.c contentType.h -o get_stats
```

## Usage

To use it, just give it execution rights by using the command ```chmod +x get_stats```
and then run it with your options. By default, -d \<DIR\> is needed and if not -E -N are detected, both news and events are printed.

### Options
-d : where is the .../fsfe-website/ dir located (note that it MUST end with / )

-b yyyy-mm-dd: date to start counting

-e yyyy-mm-dd: date to stop counting

-E : Scan events

-N: Scan news

note: for scanning both, you can use -E -N or -EN

-g DIM[,DIM...]: dimensions to group by, in order. A report is printed for each scanned content type:
- events: `year`, `series`, `tag`, `country`, `city`
- news: `year`, `tag`, `author`

Dimensions that a content type does not have are skipped for it, so `-g year,series,tag,author`
groups events by year/series/tag and news by year/tag/author. Translations of the same news item
or event are counted once.

-v: Display more debug information

-h: Access the help menu

-v: Check the program version

The utility NEEDS the -d flag to function.

## Contributing
All issues, suggestions and upgrades are welcome ;)

