; EPINOX MIDI - instalador (Inno Setup 6)
; Uso: iscc /DBuildDir=build-plugin /DConfig=Release EpinoxMidi.iss
; BuildDir = pasta de build do CMake; Config = Release ou Debug.

#ifndef BuildDir
  #define BuildDir "build-plugin"
#endif
#ifndef Config
  #define Config "Release"
#endif

[Setup]
AppId={{B7E1A3C2-5D4F-4E8A-9C61-0E91A0000002}
AppName=EPINOX MIDI
AppVersion=1.0.7
AppPublisher=Epinox Music
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
ArchitecturesAllowed=x64compatible
; Windows 10 (1607) ou mais novo: minimo do JUCE usado no build
MinVersion=10.0.14393
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=installer-out
OutputBaseFilename=EPINOX-MIDI-v{#SetupSetting("AppVersion")}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin

[InstallDelete]
; remove copias antigas (arquivo unico ou pasta) antes de instalar: evita o erro 183
Type: filesandordirs; Name: "{commoncf64}\VST3\EpinoxMidi.vst3"

[Files]
Source: "{#BuildDir}\plugin\EpinoxMidi_artefacts\{#Config}\VST3\EpinoxMidi.vst3\*"; \
  DestDir: "{commoncf64}\VST3\EpinoxMidi.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Messages]
FinishedLabel=Instalacao concluida. Abra o Ableton Live, va em Settings > Plug-ins e clique em Rescan.
