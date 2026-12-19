# qrgen
Small utility for generating QR codes and displaying them in the terminal  

A version written in c and a work-in-progress version in assembly  

## Installation
No built executables provided.  
Build with `make` either the c or the assembly version.  
Possibly the `Makefile` will need some OS specific modifications (rmdir, mkdir and run)
Needed dependencies:
- [gcc](https://gcc.gnu.org/) for the c and the assembly version
- [nasm](https://www.nasm.us/) for the assembly version

## CLI
Usage: `qrgen [flags] <text>`  
Flags:  
|Flag|Description|
|---|---|
|`-a`, `--ascii`|Print the QR code with @ ASCII symbols. Implies -d|
|`-i`, `--invert`|Invert black and white|
|`-d`, `--double`|Double the charachters per qr pixel|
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