# RSA File Encryption and Protocols
---
## Installation and Build:

The simplest way to install and build this project is by utilizing Visual Studio 2026. Earlier versions could work, but they at least require the ISO C++23 standard (preview version is fine, requires some functionality relating to ranges)

This program was developed on x64 Windows 11, and has not been tested for Linux/MacOS environments. It doesn't use any specific operating system functionality, but it may be affected by certain things such as byte order or socket implementation details.

1. Prerequisite: Boost 1.92.0 must be installed in a known path. [Download the Boost .zip from here](https://www.boost.org/releases/1.92.0/) and extract within a folder contained in your OSDisk root, "C:\\dev\\". 
> This can be changed by configuring the three project's properties; Right click project (RSACore, RSAFileCrypt, RSAProtocols), navigate **Properties** > **C/C++** > **Additional Include Directories**, change "C:\\dev\\boost_1_92_0" to the new path. For RSACore specifically, you must modify **VC++ Directories** instead of **C/C++**, which contains the **Include Directories** field. 

> **Warning:** By default, when you extract the zip, it's nested as ".\\boost_1_92_0\\boost_1_92_0". Please cut the nested folder and paste it over the outer one to ensure that the library contents are only one layer deep.

2. Using Visual Studio, press "Clone Repository" on the project startup page, or navigate to **File** > **Clone Repository**. This will ask for a repo link, which for this project, is `https://github.com/Dayshadow/RSA.git`. This should initiate a download of the three projects + solution file.
3. If things go correctly, Visual Studio should automatically recognize the solution and open it. If not, you can manually launch the cloned solution file by double clicking RSA.slnx or using **File**>**Open**>**Project/Solution** to locate it.
4. This solution is configured with one header library (RSACore) and two separately executable projects (RSAFileCrypt, RSAProtocols). In order to build and launch the latter two, right click either of them and select  **Set as Startup Project**. Once you do this, you should be able to launch the relevant project using the top navbar's start button (usually annotated Local Windows Debugger with a green play arrow). 

## Running the Programs

1. RSAFileCrypt is a simple and standalone. It's used to generate new RSA keys, as well as encrypt, decrypt, sign, and verify files relative to the project/executable path. This program generates the key files in the format used by RSAProtocols. It is not a command-line application, and running it will prompt you through the required steps to perform the various actions.
1. RSAProtocols is not standalone. By default, launching the program starts a single messaging client, and it requires a few parameters.