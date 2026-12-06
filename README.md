# lh2mqtt - LastHeard To Mqtt
This TeamSpeak 3 plugin sends the name of the currently speaking user (LastHeard) to your MQTT broker and/or the channel tab.

It is a fork of the <i>official TeamSpeak &copy; helper repository for creating native plugins</i>, see https://github.com/teamspeak/ts3client-pluginsdk

## Pre-requisites
In order to use lh2mqtt plugin, you'll need the following:
- TS3 windows or linux client, see https://teamspeak.com
- Mosquitto commandline tools, see https://mosquitto.org/download/
- only for Windows: Microsoft Visual C++ Redistributable for Visual Studio 2019 (or later) to support the compiled binaries, see https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist
- if you're using SSL to connect to your MQTT broker, you'll need the certfile (crt) of your server's certificate authority (CA), see <i>mosquitto_pub.exe</i>'s option <i>CAFILE</i>. You can e.g. download it in your browser (base64). It needs to be your main domain. If using alternative domains, it may fail (see <i>altnames</i> or <i>subjectAltName</i>, e.g. https://stackoverflow.com/questions/19787320/ssl-certificate-fails-for-ca-certificate-in-mosquitto-1-2-1-1-2-2). Place it into the icons folder `src/icons/lh2mqtt` to be considered by the build process.


## Configuration
For configuration see your TS3 plugin directory:<br/> 
- Linux: <code>$HOME/.ts3client/plugins/lh2mqtt.ini</code>
- Windows: <code>%APPDATA%\TS3Client\plugins\lh2mqtt.ini</code>

If no lh2mqtt.ini exists when starting TeamSpeak &copy;, a new file with template values will be generated.

You can open the config file via TS3 main menu 'Plugins/lh2mqtt'.


## Distribution: ts3_plugin file (windows)
Visual Studio community 2019 is used for compiling.

In order to build for different TS3 API versions (e.g. 23/24/26), change the minor version number in the following three places:
- plugin.c 
  - #define PLUGIN_API_VERSION ...
  - #define SUB_VERSION ...

*Note: SUB_VERSION will be incremented for every official release to ensure proper version tracking.*

There are two batches that should be called through postbuild events. Correct build order to create ts3_plugin file is:
1) Release/x32 (only copies x32-dll)
2) Release/x64 (copies x64-dll and creates ts3_plugin file)

ts3_plugin file can be executed to copy/install DLL an icons to your ts3 plugin folder.


## Distribution Linux:
VS Code and Makefile are used for compiling (Ubuntu).

After finishing the build, a ready-to-use archive is generated.

### Installation:
1. **Build:** Run `make tarball` in the project directory. This creates a file named `lh2mqtt-plugin.tar.gz`.
2. **Extract:** Extract the content of `lh2mqtt-plugin.tar.gz` to your computer.
3. **Install:** Inside the tarball you will see an `lh2mqtt` folder and an `lh2mqtt.so` file. Copy both the folder and the file into your TeamSpeak 3 plugins folder (e.g., `~/.ts3client/plugins/`).
4. **Automated:** Alternatively, you can run `make install` to have the files automatically copied to your TeamSpeak 3 plugins folder.

*Note: Please restart your TeamSpeak 3 client after installing or updating the plugin.*

### SSL Certificates
If you are using SSL/TLS, ensure your CA certificate (`.crt` file) is present in the plugin directory: 
`%AppData%\TS3Client\plugins\lh2mqtt\` (Windows) or `~/.ts3client/plugins/lh2mqtt/` (Linux).

*Note: Specify the absolute filename in the `[MQTT]` section of your `lh2mqtt.ini` under the key `CAFILE`.*

## GitHub
You can find the source code and latest releases for this plugin here:

https://github.com/Little-Ben/ts3client-pluginsdk-lh2mqtt

### Topic Placeholders (`{server}`, `{channel}`, `{tab}`)
If you need dynamic topic placeholders (e.g. for multiple TS3 tabs or Home Assistant), check out the fork by `black-velve-panther`:  
https://github.com/black-velve-panther/ts3client-pluginsdk-lh2mqtt

*Note: This fork is maintained independently and is not part of this repository.*

## No Warranties in any way!
Please use this repository at your own risk and without any warranty.<br/>
Code is "as is" - if you have any trouble or ideas, feel free to fork and do your thing ;-)

I am NOT affiliated with TeamSpeak &copy; in any way.