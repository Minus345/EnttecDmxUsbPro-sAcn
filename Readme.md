# Enttec Dmx USB Pro - sAcn
Simple sAcn Node which receives one sAcn Universe and sends it out via the [Enttec-DMX-USB-Pro](https://www.enttec.com/product/dmx-usb-interfaces/dmx-usb-pro-professional-1u-usb-to-dmx512-converter/) DMX Interface

## Install on Ubuntu (Debian based systems)
### Install required libs:  
`sudo apt install libftdi1-dev`

### Check Permission:
Normally on Linux you can only access usb devices with root privileges. To Fix this:

create file `/etc/udev/rules.d/99-ftdi.rules`   
add `SUBSYSTEM=="usb", ATTR{idVendor}=="0403", ATTR{idProduct}=="6001", GROUP="dialout", MODE="0666"`  
add user to group `sudo usermod -aG dialout $USER`

like shown here: 
https://pylibftdi.readthedocs.io/en/0.20.0/installation.html

## Usage
`./main Universe [Network Interface Index]`  
Network Interface is optional. If nothing is supplied the default interface is used.
If your run the program without parameters, your available network interfaces with the corresponding index are shown.

## Dependencies and useful links
libftdi https://www.intra2net.com/en/developer/libftdi/documentation/  
`sudo apt install libftdi1-dev`  
enttec dmx usb pro https://www.enttec.co.uk/de/product/dmx-usb-interfaces/dmx-usb-pro-professional-1u-usb-to-dmx512-converter/  
libE131 https://github.com/hhromic/libe131  
sAcn Specs https://tsp.esta.org/tsp/documents/docs/E1-31-2016.pdf  
https://tsp.esta.org/tsp/documents/docs/E1-31-2018.pdf