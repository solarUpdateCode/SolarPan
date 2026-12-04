[Setup]
AppName=SolarPan
AppVersion=1.0.0
AppPublisher=solaraudio
DefaultDirName={commonpf}\solaraudio\SolarPan
LicenseFile=..\LICENSE.txt
OutputDir=Output
OutputBaseFilename=SolarPan-Windows-Installer
Compression=lzma
SolidCompression=yes

[Files]
Source: "..\build\SolarPan_artefacts\Release\VST3\SolarPan.vst3\*"; DestDir: "{commoncf}\VST3\SolarPan.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\SolarPan_artefacts\Release\Standalone\SolarPan.exe"; DestDir: "{app}"; Flags: ignoreversion
