# qrgen
Small utility for generating QR codes and displaying them in the terminal

## Installation
No built executables provided.  
Build with `make`.  
Needed dependencies:
- [gcc](https://gcc.gnu.org/)

## CLI
Usage: `qrgen [flags] <text>`  
Flags:  
|Flag|Description|
|---|---|
|`-a`, `--ascii`|Print the QR code with @ ASCII symbols|
|`-i`, `--invert`|Invert black and white|
|`-u`, `--uppercasing`|Enable automatic uppercasing for smaller qr|
|`-h`, `--help`|Show help menu|

## Exit codes
|Exit code|Description|
|---|---|
|0|Success|
|1|Failure generating QR|
|2|Repeated CLI flag|
|3|Unknown CLI flag|
|4|Repeated or missing text CLI arg|