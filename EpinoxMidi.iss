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
AppVersion=0.14.0
AppPublisher=Epinox Music
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=installer-out
OutputBaseFilename=EpinoxMidi-Setup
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
