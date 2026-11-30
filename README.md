# hello-py32f003 [![GitHub license](https://img.shields.io/github/license/islandcontroller/hello-py32f003?style=flat-square)](LICENSE)

A simple "Hello World"-like project for the Puya Semiconductor PY32F003 MCU.

<p align="center"><img src="scr.png" /></p>

This project contains a simple set of modules to get the MCU running in a minimal configuration:
  - PWM animation using digital oscillator on LED pin `PB5`
  - Serial output using DMA via UART on pin `PA2`
  - Sleep mode in background task

## Requirements

* Hardware
  * [Puya Semiconductor "`PY32F003 StartKit`"](https://www.lcsc.com/product-detail/Development-Boards-Kits_PUYA-PY32F003-Startkit_C5161947.html) PY32F003 development board
  * *SEGGER J-Link* debug probe (see also: [islandcontroller/jtag-wire-adapter](https://github.com/islandcontroller/jtag-wire-adapter))
* Software
  * Linux OS or WSL installation
  * [Docker Engine](https://docs.docker.com/engine/install/debian/) (running within WSL if applicable)
  * VSCode [Dev Containers](https://marketplace.visualstudio.com/items?itemName=ms-vscode-remote.remote-containers) extension
  * (WSL only) [usbipd-win](https://learn.microsoft.com/en-us/windows/wsl/connect-usb)

## Usage

* Clone this repository using the following command. Note the use of the `--recursive` tag.
  ```
  git clone --recursive https://github.com/islandcontroller/hello-py32f003
  ```
* Open the folder in VSCode
* Connect debug probe
  * (WSL only) attach to WSL using `usbipd attach --wsl --busid <...>`. **This needs to be completed before starting the Dev Container.**
* Run the command "**Dev Containers: Reopen in Container**"
  * Check if the debug probe is recognised as a connected USB device by running `lsusb`.
  * On first launch, you may need to install some udev rules on your host machine. Copy the files to your workspace by running `setup-devcontainer` inside the container.
  * Re-open the workspace on your host and run the `install-rules` script inside the `.vscode/setup` folder.

        cd .vscode/setup
        sudo ./install-rules

  * Afterwards, restart the devcontainer.
* If prompted, select the "`Arm GNU Toolchain x.x`" CMake Kit. 
* Run "**CMake: Configure**"
* Build using "**CMake: Build [F7]**"
* Start debugging using "**Debug: Start Debugging [F5]**"
  * If you are using a *SEGGER J-Link* debug probe, run the following commands in the "*Terminal*" tab, in order to install the `PY32F003` flashloader and the missing device definitions. Then, re-try programming the device.
  
        cd Controller/PY32F003/Tools
        ./install_jlink.sh

* Continue execution once the breakpoint in `main()` is reached.

### Serial console

Connect a USB-to-UART interface (e.g. FTDI) as follows:

| Interface | Board               |
|-----------|---------------------| 
| `RX`      | `PA2` (*USART1_TX*) |
| `GND`     | `GND`               |

Then start a serial console in a "*Terminal*" tab (9600 Baud, `8N1`):

    cu -l /dev/ttyUSB0


## Licensing

If not stated otherwise in the specific file, the contents of this project are licensed under the MIT License. The full license text is provided in the [`LICENSE`](LICENSE) file.

    SPDX-License-Identifier: MIT