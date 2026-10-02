[//]: # (    SPDX-License-Identifier: GPL-3.0-or-later
)
[//]: # (    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.)

# Standard Readme

[![standard-readme compliant](https://img.shields.io/badge/readme%20style-standard-brightgreen.svg?style=flat-square)](https://github.com/RichardLitt/standard-readme)
[![REUSE status](https://api.reuse.software/badge/git.fsfe.org/marcelo.fm/get_stats/)](https://api.reuse.software/info/git.fsfe.org/marcelo.fm/get_stats/)

A tool for generating statistics by language and date of the articles and news published between two dates.



## Table of Contents

- [get_stats](#standard-readme)
    - [Table of Contents](#table-of-contents)
    - [Background](#background)
    - [Install](#install)
    - [Usage](#usage)
        - [Generator](#generator)
    - [Badge](#badge)
    - [Example READMEs](#example-readmes)
    - [Related Efforts](#related-efforts)
    - [Maintainers](#maintainers)
    - [Contributing](#contributing)
        - [Contributors](#contributors)
    - [License](#license)


## Build

In order to build the tool, you need to install gcc and run:
```sh
gcc main.c  languages.h arguments.h languages.c arguments.c statistics.h statistics.c contentType.h -o get_stats
```

## Usage

To use it, just give it execution rights by using the command ```chmod +x get_stats```
and then run it with your options.

### Options
-d : where is the .../fsfe-website/ dir located (note that it MUST end with / )

-b yyyy-mm-dd: date to start counting

-e yyyy-mm-dd: date to stop counting

-E : Only scan events

-N: Only scan news

-v: Display more debug information

-h: Access the help menu

-v: Check the program version

The utility NEEDS the -d flag to function.

### Contributing
All issues, suggestions and upgrades are wellcome ;)

