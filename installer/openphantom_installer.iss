; The retail game from the player's own disc.
;
; The disc: finding it, reading it, expanding its archive, the registry entries and the shortcuts.
; Everything optional is in the includes at the bottom.
;
; No game data is compiled in; the game comes off the player's own disc. Everything else this
; installs is carried inside it, in dist\, and Setup fetches nothing. That
; includes FFmpeg, which the cutscene converter would otherwise download on first use.
;
; Executables carried here: the archive extractor built from src\is3_extract\, FFmpeg for the
; cutscene converter, and the converter itself. Nothing is executed after installation; there is
; no [Run] section at all. Microsoft's Visual C++ redistributable used to be carried and is not:
; every binary this project builds links the static runtime, so there is nothing to install.
;
; The disc is copied with Flags: external rather than by a helper process; that lets Inno
; record every file it wrote. The uninstaller then removes exactly those and leaves the rest, so it
; never has to delete the whole directory with the saved games in it.
;
; A folder that already holds a whole game can be updated instead: only the patch is written, the disc
; is not asked for, and the player's settings are carried into the new files. UpdatesOnly is the one
; answer to whether that is what this run does.

#define GameName "Star Wars Episode I: The Phantom Menace"

; The same title with the colon taken out, and it exists only to be part of a filename.
;
; A shortcut is a file, and a colon cannot be in a Windows filename. NTFS does not reject one: it
; reads what follows as an alternate data stream, so `{commondesktop}\{#GameName}` asked for a file
; called "Star Wars Episode I" carrying a stream named " The Phantom Menace.lnk". That is what got
; created. The visible file is zero bytes, Explorer draws it as a blank page because it has no
; extension to recognise, and double clicking it does nothing, while the real shortcut sits in the
; stream where nothing can open it. No error is reported at any point.
;
; So {#GameName} stays exactly as it is for AppName, where it is displayed rather than written to
; disc and the colon is correct, and everything under [Icons] uses this instead. The separator is a
; dash because that is what LucasArts themselves used when they hit this, which is visible in the
; Start menu to this day: "LucasArts\Star Wars - Battle for Naboo".
#define ShortcutName "Star Wars Episode I - The Phantom Menace"

; OUR version, not the game's. Written once because it reaches two places that must agree: the
; version the wizard shows and the version resource of the built executable. They were separate
; literals and they drifted, so a build shipped as one version announced itself as another.
;
; The file name deliberately carries no version. The release artefact is named exactly what this
; produces, so there is no rename step between building and shipping, and the version is still in
; the file for anyone who opens its properties.
;
; Note what this is NOT: the v1.0 in GameKey below is the retail registry key and the v1.0 in the
; PowerShell path is Windows own, neither of them moves when this does.
;
; The installer's number follows the patch it carries: the first number is one higher than the
; patch's and the other two are the same, so patch 1.0.0 ships in installer 2.0.0 and patch 1.0.1
; in installer 2.0.1. PatchVersion in src\openphantom_patch.iss holds the patch's number, and the
; build stops there when the two break that rule.
;
; Inno writes AppVersion into Add/Remove Programs. 2.0.0 sits above every installer released
; before it, including the one whose own properties still read 1.5.0.
;
; Nothing here compares versions. An existing installation is found by AppId and the player is asked
; what to do with it, so no number decides whether an install is allowed.
;
; Tagged with an i in front, the prefix the installer has always used. The patch's tag has a v.
#define AppVer "2.0.3"

; A name behind the number for a build handed out between two releases, given as
; ISCC "/DAppLabel=Beta". A release leaves it out, unless its files are replaced under the same
; number: the second installer of 2.0.3 was built with "/DAppLabel=Hotfix".
#ifdef AppLabel
  #define AppVerText AppVer + " " + AppLabel
#else
  #define AppVerText AppVer
#endif

; The extractor that turns the disc's GAMEDATA\GOBS\BIG.Z into big.lab. Built from src\is3_extract\.
#define ExtractorExe "src\is3_extract\build\Release\is3_extract.exe"

; Written once because every row in [Registry] needs it verbatim. A typo in one of nine copies makes
; a second key the game never looks in, and nothing reports that.
#define GameKey "SOFTWARE\LucasArts Entertainment Company LLC\The Phantom Menace\v1.0"

[Setup]
; Never change AppId. It is what tells Windows that a later build is an upgrade of this program
; rather than a second copy of it.
AppId={{7C5AF842-8C19-4B17-CCA0-9AE3A49BD10E}
AppName={#GameName}
AppVersion={#AppVerText}

; AppName is the game, so these are the only place the installer says where it came from. All three
; links go to the project rather than to a personal page.
AppPublisher=J0nny and Chip-Biscuit
AppPublisherURL=https://github.com/OpenPhantom/OpenPhantom
AppSupportURL=https://github.com/OpenPhantom/OpenPhantom/issues
AppUpdatesURL=https://github.com/OpenPhantom/OpenPhantom/releases
DefaultDirName={commonpf32}\LucasArts\The Phantom Menace

; Always ask where to install, even on a reinstall.
;
; The default is auto, which hides the page whenever Setup finds a previous installation of this
; AppId and silently reuses the folder recorded in its uninstall key. That is the wrong default
; here for the same reason UsePreviousSetupType is: somebody rerunning this to update a patch gets
; no say in where it lands, and no indication that a folder was chosen for them.
;
; UsePreviousAppDir is left alone, so the page still opens on the previous folder. It is offered
; rather than imposed.
DisableDirPage=no
DefaultGroupName=LucasArts\The Phantom Menace
OutputBaseFilename=OpenPhantom_Installer

; The version resource of the produced installer. Without this Inno stamps its own compiler version
; on it, so the file properties would name Inno's release rather than ours.
VersionInfoVersion={#AppVer}
VersionInfoTextVersion={#AppVerText}
VersionInfoProductTextVersion={#AppVerText}
; Built installers are kept out of the repository; they are rebuilt from this script.
OutputDir=output
; TPM.EXE and not WMAIN.EXE, for the reason set out above [Icons]: WMAIN.EXE carries no icon.
UninstallDisplayIcon={app}\TPM.EXE
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin

; Reinstalling starts from the first type again rather than from what was chosen last time.
;
; The default is yes, and it restores both the type and the ticked components out of the registry.
; That is the safer behaviour in general and it is being given up deliberately: this installer is
; how the patch is updated, so the same person runs it again after components have been added, and
; a restored selection silently leaves every new one unticked. Starting from "everything" each time
; is how an update installs the whole patch.
;
; The cost would be that somebody who deliberately took less than everything is offered everything
; again. On an update ShowLastChoice in src/kept_settings.iss unticks the parts that were left out last
; time, and only those, so a new part is still ticked.
UsePreviousSetupType=no

; A log is written, always, to the user's temp folder. This installer writes into a folder that
; belongs to somebody else, and two of the things it decides there are invisible afterwards: which
; saved games it carried out and back around a clean reinstall, and which of the bundled chapter
; saves it skipped because a slot was already in use. Both are recorded, and neither leaves any
; other trace, so without a log the only way to answer "did it touch my saves" is to have watched.
;
; Found the hard way: the skip decision was given a log line and the first installation that
; exercised it produced no log to read it in, which left a save handling change unverifiable by
; anything short of running it twice with a hex editor.
SetupLogging=yes

; Signed only when the build asks for it with /DSIGN, which sign_installer.ps1 passes together with
; the command itself as /Ssigntool=... . The command is not written here because it names one
; person's certificate and one machine's signtool.
;
; Given a SignTool, Inno signs the uninstaller before embedding it and then Setup, so the uninstaller
; left in the game folder carries the same signature as the download. Signing the finished file
; afterwards would leave that one unsigned, and Windows would show it as from an unknown publisher.
#ifdef SIGN
SignTool=signtool
#else
#pragma message "Not signed. sign_installer.ps1 makes a signed build."
#endif

; The installer stays in 32-bit mode. Windows then redirects its HKLM\SOFTWARE writes into
; WOW6432Node by itself, which is where the 32-bit game looks for them.

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "german";  MessagesFile: "compiler:Languages\German.isl"

; Inno's own welcome text names only the program. This is the one page everybody sees.
[Messages]
english.WelcomeLabel1=The OpenPhantom installer {#AppVerText}
english.WelcomeLabel2=This installs Star Wars Episode I: The Phantom Menace from your own disc, and then the OpenPhantom patches that make it run properly on a current machine.%n%nIf the game is already installed, this can update the patches on their own, without the disc.%n%nBy J0nny and Chip-Biscuit.
german.WelcomeLabel1=Das OpenPhantom Installationsprogramm {#AppVerText}
german.WelcomeLabel2=Es installiert Star Wars Episode I: Die dunkle Bedrohung von Ihrer eigenen CD und danach die OpenPhantom-Patches, mit denen es auf einem heutigen Rechner sauber läuft.%n%nIst das Spiel schon installiert, können die Patches auch allein aktualisiert werden, ohne die CD.%n%nVon J0nny und Chip-Biscuit.

[Types]
; Listed first, so it is the preselected one. Every component row carries "everything", so
; this type is the one that leaves nothing unticked.
Name: "everything"; Description: "{cm:TypeEverything}"
Name: "full";   Description: "{cm:TypeFull}"
Name: "base";   Description: "{cm:TypeBase}"
Name: "custom"; Description: "{cm:TypeCustom}"; Flags: iscustom

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Dirs]
; The game writes its settings and saves inside its own folder and neither path is configurable, so
; in Program Files it cannot save at all unless these two are writable.
Name: "{app}";       Permissions: users-modify
Name: "{app}\Save";  Permissions: users-modify

[Files]
; dontcopy keeps this out of the installation: PrepareToInstall unpacks it into the temporary folder,
; runs it once, and it is gone. signonce has a signed build sign it in place before storing it, with
; the same command as Setup, since it is ours and runs on the player's machine with Setup's rights.
; Without SignTool the flag does nothing.
Source: "{#ExtractorExe}"; Flags: dontcopy signonce

; PrepareToInstall has already produced this from the disc, so by now it exists and Inno copies and
; records it like any other file.
Source: "{tmp}\big.lab"; DestDir: "{app}"; Flags: external ignoreversion; Check: ReadsDisc

; Everything below is read off the disc at install time, and none of it on an update. The wizard has already checked that the five
; landmarks of a genuine disc are there.

; The launcher, at the root of the disc.
Source: "{code:DiscPath}\TPM.EXE"; DestDir: "{app}"; Flags: external ignoreversion; Check: ReadsDisc

; The program itself and the audio and video runtimes beside it. They go into the root of the
; installation and not into a BIN folder, because that is where the shortcuts and the registry
; entry below expect WMAIN.EXE to be.
Source: "{code:DiscPath}\GAMEDATA\BIN\*"; DestDir: "{app}"; \
    Flags: external ignoreversion recursesubdirs createallsubdirs; Check: ReadsDisc

; Cutscene audio and music, which the game reads from these two folder names.
Source: "{code:DiscPath}\GAMEDATA\JCG\*"; DestDir: "{app}\JCG"; \
    Flags: external ignoreversion recursesubdirs createallsubdirs; Check: ReadsDisc
Source: "{code:DiscPath}\GAMEDATA\MUSIC\*"; DestDir: "{app}\MUSIC"; \
    Flags: external ignoreversion recursesubdirs createallsubdirs; Check: ReadsDisc

; The localisation archive, at the root rather than in GOBS. VOICE.LAB is not on every pressing;
; some releases keep the spoken lines inside big.lab instead, so it is the one file here allowed
; to be absent, and this is the only place in the tree where that flag is correct.
Source: "{code:DiscPath}\GAMEDATA\GOBS\LOCALIZE.LAB"; DestDir: "{app}"; \
    Flags: external ignoreversion; Check: ReadsDisc
Source: "{code:DiscPath}\GAMEDATA\GOBS\VOICE.LAB"; DestDir: "{app}"; \
    Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc

; The whole data tree a second time, under its own name. This is what lets the game run without
; the disc in the drive: the registry entry below points its CD path at the installation folder,
; and the game then finds GAMEDATA where it expects to find it on the disc.
;
; Two files are held back, and together they are about 747 MB of the disc:
;   BIG.Z       is 711 MB on the pressing although its archive is only the first 81 MB of that;
;               the rest is filler that exists to shape the disc, and the useful part has already
;               been expanded into big.lab.
;   MENACE.DAT  begins with byte-identical content to BIG.Z but stops short of the archive's end,
;               so it cannot be unpacked and nothing reads it.
Source: "{code:DiscPath}\GAMEDATA\*"; DestDir: "{app}\GAMEDATA"; \
    Excludes: "\GOBS\BIG.Z,\GOBS\MENACE.DAT"; \
    Flags: external ignoreversion recursesubdirs createallsubdirs; Check: ReadsDisc

; ---- support files from the disc's INSTALL folder ----------------------------------------------
; Named one by one rather than copied wholesale, because that folder also holds the original
; 16-bit setup program, which must not end up in the installation. Which of them a given pressing
; carries varies, so each may be absent.
Source: "{code:DiscPath}\INSTALL\DSETUP.DLL";   DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\DSETUP16.DLL"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\DSETUP32.DLL"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\INSTDX50.EXE"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\LAUNCHER.INI"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\LICENSE.TXT";  DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\README.RTF";   DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\README.TXT";   DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist isreadme; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\REGISTER.EXE"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\SYSCHECK.EXE"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\SYSCHECK.INI"; DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc
Source: "{code:DiscPath}\INSTALL\WEBSITE.EXE";  DestDir: "{app}"; Flags: external ignoreversion skipifsourcedoesntexist; Check: ReadsDisc

[Registry]
; What the game itself reads. The installer runs in 32-bit mode, so these land under WOW6432Node
; without the key path having to say so.
;
; "CD Path" is the one that matters: it is where the game looks for GAMEDATA, and pointing it at
; the installation folder is what removes the need for the disc in the drive.
;
; uninsdeletekey sits on the first row only. It removes the whole key, so a second one would not
; make it any more removed; putting it on the row that creates the key is what keeps that readable.
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "Install Path"; ValueData: "{app}"; Flags: uninsdeletekey
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "CD Path";      ValueData: "{app}"
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "Source Path";  ValueData: ".\"
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "Source Dir";   ValueData: ".\"
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "Executable";   ValueData: "{app}\WMAIN.EXE"
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "Analyze Path"; ValueData: "{app}\SYSCHECK.EXE"
; A full installation, in the original installer's own numbering.
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: dword;  ValueName: "InstallType";  ValueData: $00000001
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "JoystickID";   ValueData: "1"
Root: HKLM; Subkey: "{#GameKey}"; \
    ValueType: string; ValueName: "SoundCard";    ValueData: "TRUE"

; So that the era's launchers and shortcuts can find TPM.EXE by name alone.
Root: HKLM; Subkey: "SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\TPM.EXE"; \
    ValueType: string; ValueName: "";     ValueData: "{app}\TPM.EXE"; Flags: uninsdeletekey
Root: HKLM; Subkey: "SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\TPM.EXE"; \
    ValueType: string; ValueName: "Path"; ValueData: "{app}"

; There is deliberately no HIGHDPIAWARE compatibility flag here, although the installer this
; replaces set one. Two reasons, and the first is decisive: the flag lives in a per-user key, this
; installer needs administrator rights, and when Windows elevates by asking for another account's
; credentials the flag is written into THAT account's registry, so it takes effect for a user who
; will never play the game. The compiler warns about exactly this. The second reason is that the
; setting changes the coordinate space a window is placed in, which is the same thing the
; resolution fix works in, and the two have never been tried together.

; WMAIN.EXE is what runs, and TPM.EXE is what the icon comes from. Those have to be two different
; files here. A shortcut with no IconFilename takes its icon from whatever it points at, and
; WMAIN.EXE has no resource directory at all: no icon, no version information, nothing. Windows then
; falls back to the blank page it shows for a file type it does not know, the page the desktop
; shortcut looked like before this line existed.
;
; Of the six executables the disc carries, WMAIN.EXE is the only one with no icon. TPM.EXE is the
; one to borrow from: it is the original launcher, it is copied unconditionally above, and it is the
; file the disc check looks for, so it cannot be absent while the game is installed. Its icon is the
; LucasArts logo, one 32x32 image at 16 colours, which is the era it comes from. It will look coarse
; at the sizes a modern desktop draws, a deliberate trade against inventing artwork.
[Icons]
Name: "{group}\{#ShortcutName}"; Filename: "{app}\WMAIN.EXE"; WorkingDir: "{app}"; \
    IconFilename: "{app}\TPM.EXE"
Name: "{group}\{cm:UninstallProgram,{#ShortcutName}}"; Filename: "{uninstallexe}"
Name: "{commondesktop}\{#ShortcutName}"; Filename: "{app}\WMAIN.EXE"; WorkingDir: "{app}"; \
    IconFilename: "{app}\TPM.EXE"; Tasks: desktopicon

; There is deliberately no [UninstallDelete] section. Inno removes the files it installed; saved
; games, settings and anything a player added afterwards are not ours to delete. The folder stays
; behind with those in it, the intended outcome.

; Nothing is downloaded during installation, so there is no download hash to check. Everything the
; installer places is compiled into it out of dist and is covered by Setup's own integrity check.

; One include per subject. DSOAL hangs off the patch component, so it comes before the saves,
; which does not, and the patch keeps one unbroken subtree in the component list.
#include "src\openphantom_patch.iss"
#include "src\dsoal.iss"
#include "src\complete_saves.iss"

[CustomMessages]
english.DiscPageCaption=Find your game disc
english.DiscPageDescription=This installer contains no game data
english.DiscPageText=You need your own disc of Star Wars Episode I: The Phantom Menace, or an image of it.%n%nPick the top folder of the disc. That is the one holding TPM.EXE and GAMEDATA.
english.DiscPageLabel=Disc or mounted image:
english.PackedGame=This disc cannot be patched.%n%nIts game program, WMAIN.EXE, is packed differently from the English release, and the patches cannot read it. The Italian release is known to be like this.%n%nThis has worked for another language: install from an English disc, then copy LOCALIZE.LAB and, if it is there, VOICE.LAB from GAMEDATA\GOBS on this disc into the game folder. That brings back the text and voices of your language.%n%nInstall from this disc anyway?
english.NotADisc=This folder is not the game disc.%n%nThese are missing:%n%n%1%nPick the top folder of the disc, not a folder inside it.
english.TypeEverything=Full installation, everything
english.TypeFull=The patched game, without the extras
english.TypeBase=The original game only, without patches
english.TypeCustom=Choose what to install
english.CompPatch=The following OpenPhantom patches are installed
english.CompWrapper=Translates the old DirectDraw 7 graphics to Direct3D 9
english.CompCrtCopy=Fixes a copy loop bug
english.CompGroundClip=Stops characters being pushed through the floor
english.CompResolution=Patch for more native and higher resolutions in the game
english.CompFramerate=Frees the frame rate from 30, with camera, animation and effects adjusted for it
english.CompFov=Adjustable field of view, with a slider in the video options
english.CompHud=Display and text are no longer stretched on wide screens
english.CompInput=New input options, for example free look and sideways movement
english.CompController=Controller support: right stick looks, Start pauses, the triggers roll
english.CompUpdateNotice=Tells you when a newer version is out. Asks GitHub once a day, installs nothing
english.CompDialogueAnim=Stops a talking character's head animation carrying into the next line
english.CompDialogueMenu=Keeps a conversation open while the character's first line is still being spoken, instead of releasing you and repeating it
english.CompCameraHandback=Gives the camera back when a conversation ends, instead of leaving it stuck on that shot
english.CompAudio=Audio bugfix
english.CompSfxVolume=Fixes the audio settings not being saved correctly
english.CompDecal=Brings back shadows, scorch marks and footprints
english.CompRenderGuard=Extra memory protection while rendering
english.CompLargeTex=Allows larger textures (only matters for later mods)
english.CompDevOverlay=New developer panel with the cheats
english.CompFmvPlayer=Plays the cutscenes as MP4 and installs the tools for it
english.CompFmvRuntime=The player needed for that. Carried in this installer
english.CompViewDist=Fog now hides the draw distance (nicer at a higher FOV)
english.CompSky=Skies behind the levels, picked in the developer panel, and those of levels made in the editor. Off until you pick one
english.CompDismember=Lightsaber dismemberment (mod)
english.CompCrashRep=Writes a crash report
english.CompSoundLife=Fixes a save and load crash
english.CompDiag=Logs for fault finding. Everything off until you switch it on
english.CompFestive=Christmas: snow, Santa hats, snowballs, a sleigh and more. All off until you switch it on
english.CompMultiplayer=Co-op for up to four players, on your own network or over the internet
english.CompDsoal=Restores the 3D sound audio option
english.DsoundTaken=A different dsound.dll is already in the game folder and could not be moved aside:%n%n      %1%n%nNothing was installed. Sound support needs that exact name, and this installer never deletes a file it did not put there.%n%nUsually the game is still running. Close it and start again, or go back and untick sound support.
english.OldWrapperFailed=An earlier version of this installer put the controller wrapper here, and it could not be moved aside:%n%n      %1%n%nEverything is installed and the game runs. On most machines that old file is never loaded and nothing is wrong.%n%nUsually the game is still running. If your controller behaves oddly, close the game and rename that file yourself.
english.CompSaves=Saved games, one at the start of each chapter (for the shipped levels; a modded level needs a new game)
english.SavesFailed=Not all of the saved games could be copied into:%n%n      %1%n%nEverything else is installed and the game runs. Your own saved games were not touched.%n%nUsually the folder is write protected or the game is still running.
english.ReinstallCaption=The game is already installed here
english.ReinstallDescription=What should happen to it?
english.ReinstallText=The game is already in:%n%n      %1%n%nAn update brings in the new patches and leaves the rest as it is: your saved games, your settings, your controls and your converted films. You do not need the disc.%n%nThe other choices install the game again from the disc. A fresh folder is the only one where you know what is in it, which helps if patches from elsewhere were put there.
english.ReinstallTextParts=There is already an installation in:%n%n      %1%n%nParts of the game are missing there, so it cannot be updated and has to be installed from the disc.%n%nIt may hold patches from elsewhere. Those often use the same file names as ours. Then ours are installed but never run. A fresh folder is the only one where you know what is in it. Your saved games and settings are kept either way.
english.ReinstallUpdate=Update the patches and keep everything else, no disc needed (recommended)
english.ReinstallClean=Delete it first, then install fresh from the disc
english.ReinstallOver=Install over it from the disc and keep what is already there
english.ReinstallElsewhere=Install into a different folder instead
english.ReinstallBrowse=Choose the folder to install into
english.RemoveFailed=The installation in %1 could not be deleted.%n%nNothing was installed and your saved games are untouched.%n%nUsually the game is still running. Close it and start again.
english.ConfirmClean=Everything in this folder will be deleted:%n%n      %1%n%nKept and put back afterwards: your saved games, your settings in obi.ini, your saved controls in my_controls.ini, your converted cutscenes, and your current ini files under the ending .previous.%n%nEverything else is gone, including files other patches left there. This cannot be undone.%n%nDelete the folder and install fresh?
english.WrapperFound=The game folder already has a different graphics wrapper:%n%n%1%nTwo wrappers cannot work side by side. They use the same file names, so the game reaches only one of them and the other is never asked. Nothing reports this. You simply get settings that do nothing.%n%nDelete the installation first and install fresh from the disc? Your saved games, settings and converted cutscenes are kept.%n%nIf you choose No, nothing changes and our graphics wrapper cannot be installed. Untick it on the next page to keep yours.
english.WrapperBlocks=Our graphics wrapper cannot be installed over the one that is already there:%n%n%1%nReplacing it would break a working setup that is not ours. Nothing was installed.%n%nGo back one page and untick the graphics wrapper. Or close Setup, move that file away yourself, and start again.%n%nEverything else in the patch installs either way.
english.PreserveFailed=Your current ini files could not be backed up in:%n%n      %1%n%nNothing was installed. This version replaces them with its own and keeps yours under the ending .previous, so it stops rather than overwrite a file it could not back up first.%n%nUsually the folder is write protected or the game is still running.
english.MoviePageCaption=Cutscene quality
english.MoviePageDescription=How the cutscenes should be converted
english.MoviePageText=The cutscenes are stored in a video format from 1999. They are converted once, now, into a modern one that plays smoothly today.%n%nThe original size is recommended. The films never had more detail than that, so a larger size mostly costs disc space and shows you nothing extra.%n%nConverting takes a few minutes and needs no internet connection.
english.MovieOptOriginal=Keep the original size (recommended, smallest files)
english.MovieOpt1080=Enlarge to 1080p
english.MovieOpt1440=Enlarge to 1440p
english.MovieOpt2160=Enlarge to 4K (much larger files, no more detail)
english.MovieOptLater=Not now. I will run tools\Convert Movies.bat myself later
english.ScalingPageCaption=Cutscene shape
english.ScalingPageDescription=The films are almost square, your screen is not
english.ScalingPageText=One of the two has to give.%n%nYou can change this whenever you like. It is read while a film plays, so it also applies to films you converted earlier.%n%nYou find it later in engine_fixes.ini under [fmv_player] Scaling.
english.ScalingLetterbox=Keep the original shape, with black bars at the sides (recommended)
english.ScalingStretch=Fill the whole screen. Nothing is cut off, faces get a little wider
english.FpsPageCaption=Frame rate
english.FpsPageDescription=How many frames per second the game should draw
english.FpsPageText=Without a limit this engine draws many hundreds of frames per second. Your screen cannot show them, and it costs you a fully loaded processor core and a loud fan.%n%nYour screen shows frames at its own rate, so a limit that does not match it repeats some frames and not others, a slight judder on everything moving even while the frame counter reads steady. The first option caps the game at your screen's rate, read every time it starts, and in a scene the machine cannot hold at that rate it steps down to a half or a third of it, where every frame is still shown the same number of times, and back up when the scene clears. The second holds the screen's rate and never steps.%n%nYou can change this later in the game's own menu, or in engine_fixes.ini under [framerate_fix].
english.FpsOptAuto=Automatic: my screen's rate, lower in a heavy scene (recommended)
english.FpsOptMatch=My screen's rate exactly, whatever it refreshes at
english.FpsUnlimited=No limit, as fast as the machine manages
english.FpsOwn=Own limit
english.FpsBadValue=That is not a valid frame rate.%n%nEnter a whole number from 0 to 1000. 0 means no limit.
english.SettingsFailed=These settings could not be written into engine_fixes.ini:%n%n%1%nEverything is installed and the game runs. Every setting has a sensible default, so nothing is broken.%n%nYou can set them yourself in engine_fixes.ini next to WMAIN.EXE.
english.ConvertPageCaption=Converting the cutscenes
english.ConvertPageDescription=This happens once. After that the game plays the converted films.
english.ConvertPreparing=Getting ready...
english.StartSizePageCaption=Starting resolution
english.StartSizePageDescription=What size the game should run at
english.StartSizePageText=The game keeps one resolution in its own settings file and starts at it every time. This is where that is set.%n%nThe menus follow whatever you choose, at any size, and so does the rest of the picture. Nothing has to be prepared beforehand and nothing is downloaded.%n%nYou can change it again later from the game's own options screen, or from the OpenPhantom dev menu while you play.
english.StartSizeOptScreen=Fit this screen, %1 (recommended)
english.StartSizeOpt1080=1920 x 1080
english.StartSizeOpt1440=2560 x 1440
english.StartSizeOpt2160=3840 x 2160
english.StartSizeOptOwn=Another size:
english.StartSizeOptLeave=Leave the setting as it is
english.StartSizeBadSize=Type the screen size as width x height, for example 2560x1440. It has to be between 640x480 and 3840x2160.
english.OldMenuArtFound=This installation has a menu_hd folder, which an older version of OpenPhantom made to enlarge the menu artwork on disk.%n%nIt is no longer needed. The patch now enlarges the menus as the game loads them, at whatever size you play at, and keeping the folder holds the menus at the one resolution it was made for.%n%nDelete it and free the space?
english.OldMenuArtFailed=The menu_hd folder could not be deleted. You can remove it by hand whenever you like; nothing depends on it.
english.ConvertWorking=Converting the cutscenes...
english.ConvertDone=The cutscenes were converted.%n%n%1%n%nNothing else is needed. The game uses them from now on.
english.ConvertKept=The cutscenes were left as they were.%n%n%1%n%nConverted films were already in the game folder, so nothing was encoded and the size you chose was not applied to them.%n%nTo redo them at that size, delete the movies_hd folder beside the game and run tools\Convert Movies.bat.
english.ConvertNoFilms=There were no cutscenes to convert.%n%n%1%n%nNo .BIK files were found beside the game, so nothing was encoded.%n%nThe game is installed and runs. If you expected films, check that GAMEDATA\MOVIE has them.
english.ConvertPartly=Not all cutscenes were converted.%n%n%1%n%nThe game is installed and runs. Films that were not converted play as before.%n%nYou can try again any time with tools\Convert Movies.bat in the game folder.
english.ConvertFailed=The cutscenes could not be converted. The converter stopped with code %1.%n%nThe game is installed and runs, and all films play as before.%n%nYou can try again any time with tools\Convert Movies.bat in the game folder.
english.ConvertNoScript=The conversion tool was not found:%n%n      %1%n%nThe game is installed and runs, and the films play as before.
english.RestoreFailed=Your saved games and settings were backed up, but not all of them could be copied back.%n%nThey are still here, and they are deleted when this window closes:%n%n      %1%n%nCopy the contents of that folder into the game folder before you close Setup.
english.CarryOverFailed=Your saved games, settings and converted films could not all be backed up to:%n%n      %1%n%nNothing was installed and nothing was deleted. Your installation is exactly as it was.%n%nUsually the drive with the temporary folder is full. Converted films are video and need space.%n%nFree some space, or choose to install over the existing files instead.
english.DinputTaken=A different dinput.dll is already in the game folder, and the name dinput_orig.dll is taken as well:%n%n      %1%n%nThe patch needs the first name and keeps the old file working under the second. Here it would have to delete one of the two.%n%nNothing was installed. Rename or move one of them, then start again.
english.DiscFound=The game disc was found. Click Next to install from it.
english.Expanding=Unpacking the game archive from the disc. That is about 80 MB and can take a minute from a disc drive.
english.ExpandFailed=The game archive GAMEDATA\GOBS\BIG.Z on the disc could not be unpacked. The unpacker stopped with code %1.%n%nNothing was installed. Usually the disc is scratched or unreadable.%n%nDetails:%n%2

german.DiscPageCaption=Spiel-CD suchen
german.DiscPageDescription=Dieses Installationsprogramm enthält keine Spieldaten
german.DiscPageText=Sie brauchen Ihre eigene CD von Star Wars Episode I: Die dunkle Bedrohung oder ein Abbild davon.%n%nWählen Sie das oberste Verzeichnis der CD. Das ist das mit TPM.EXE und GAMEDATA darin.
german.DiscPageLabel=CD oder eingebundenes Abbild:
german.PackedGame=Diese CD kann nicht gepatcht werden.%n%nIhr Spielprogramm, die WMAIN.EXE, ist anders verpackt als in der englischen Fassung, und die Patches können es nicht lesen. Bekannt ist das von der italienischen Ausgabe.%n%nBei einer anderen Sprachfassung hat dieser Weg geholfen: Installieren Sie von einer englischen CD. Kopieren Sie danach LOCALIZE.LAB und, falls vorhanden, VOICE.LAB aus GAMEDATA\GOBS dieser CD in das Spielverzeichnis. Das bringt die Texte und Stimmen Ihrer Sprache zurück.%n%nTrotzdem von dieser CD installieren?
german.NotADisc=Dieses Verzeichnis ist nicht die Spiel-CD.%n%nDas fehlt:%n%n%1%nWählen Sie das oberste Verzeichnis der CD, nicht eines darin.
german.TypeEverything=Vollständige Installation, alles
german.TypeFull=Das gepatchte Spiel, ohne die Extras
german.TypeBase=Nur das Originalspiel, ohne Patches
german.TypeCustom=Auswählen, was installiert wird
german.CompPatch=Folgende OpenPhantom-Patches werden installiert
german.CompWrapper=Übersetzt die alte DirectDraw-7-Grafik nach Direct3D 9
german.CompCrtCopy=Behebt einen Kopierschleifen-Bug
german.CompGroundClip=Verhindert, dass Charaktere durch den Boden gedrückt werden
german.CompResolution=Patch für mehr native und höhere Auflösungen im Spiel
german.CompFramerate=Löst die Bildrate von 30, mit angepasster Kamera, Animation und Effekten
german.CompFov=Einstellbares Sichtfeld, mit einem Regler in den Videooptionen
german.CompHud=Anzeige und Schrift werden auf breiten Bildschirmen nicht mehr verzerrt
german.CompInput=Neue Eingabeoptionen, z. B. freie Sicht und Seitwärtsbewegungen
german.CompController=Controller-Unterstützung: rechter Stick blickt, Start pausiert, die Trigger rollen
german.CompUpdateNotice=Sagt Ihnen, wenn eine neuere Version erschienen ist. Fragt einmal am Tag bei GitHub nach, installiert nichts
german.CompDialogueAnim=Beendet die Sprechanimation einer Figur, sobald die nächste Zeile beginnt
german.CompDialogueMenu=Hält ein Gespräch offen, solange die erste Zeile der Figur noch gesprochen wird, statt es abzubrechen und die Zeile zu wiederholen
german.CompCameraHandback=Gibt die Kamera nach einem Gespräch wieder frei, statt sie auf der Szeneneinstellung stehen zu lassen
german.CompAudio=Audio-Bugfix
german.CompSfxVolume=Bugfix für die korrekte Speicherung der Audio-Einstellungen
german.CompDecal=Holt Schatten, Brandflecken und Fußspuren zurück
german.CompRenderGuard=Zusätzlicher Speicherschutz beim Rendern
german.CompLargeTex=Erlaubt größere Texturen (nur für spätere Mods wichtig)
german.CompDevOverlay=Neues Entwicklerfenster mit den Cheats
german.CompFmvPlayer=Spielt die Zwischensequenzen als MP4 und installiert die Werkzeuge dafür
german.CompFmvRuntime=Der dafür nötige Abspieler. In diesem Installationsprogramm enthalten
german.CompViewDist=Nebel verdeckt jetzt die Draw-Distance (bei höherem FOV schöner)
german.CompSky=Himmel hinter den Levels, wählbar im Entwicklerfenster, und der Himmel von Levels aus dem Editor. Aus, bis Sie einen wählen
german.CompDismember=Lichtschwert-Amputation (Mod)
german.CompCrashRep=Schreibt einen Absturzbericht
german.CompSoundLife=Behebt einen Absturz beim Speichern und Laden
german.CompDiag=Protokolle zur Fehlersuche. Alles aus, bis Sie es einschalten
german.CompFestive=Weihnachten: Schnee, Weihnachtsmützen, Schneebälle, ein Schlitten und mehr. Alles aus, bis Sie es einschalten
german.CompMultiplayer=Koop für bis zu vier Spieler, im eigenen Netzwerk oder über das Internet
german.CompDsoal=Wiederherstellung der 3D-Klang-Audio-Option
german.DsoundTaken=Im Spielverzeichnis liegt bereits eine fremde dsound.dll, die nicht beiseitegelegt werden konnte:%n%n      %1%n%nEs wurde nichts installiert. Die Klang-Unterstützung braucht genau diesen Namen, und dieses Installationsprogramm löscht keine Datei, die es nicht selbst angelegt hat.%n%nMeist läuft das Spiel noch. Beenden Sie es und starten Sie erneut, oder gehen Sie zurück und wählen Sie die Klang-Unterstützung ab.
german.OldWrapperFailed=Eine frühere Fassung dieses Installationsprogramms hat den Controller-Wrapper hier abgelegt, und er konnte nicht beiseitegelegt werden:%n%n      %1%n%nAlles ist installiert und das Spiel läuft. Auf den meisten Rechnern wird diese alte Datei nie geladen und es ist nichts kaputt.%n%nMeist läuft das Spiel noch. Falls sich Ihr Controller seltsam verhält, beenden Sie das Spiel und benennen Sie die Datei selbst um.
german.CompSaves=Spielstände, je einer zu Beginn jedes Kapitels (für die mitgelieferten Level; ein modifizierter Level braucht ein neues Spiel)
german.SavesFailed=Es konnten nicht alle Spielstände kopiert werden nach:%n%n      %1%n%nAlles Übrige ist installiert und das Spiel läuft. Ihre eigenen Spielstände wurden nicht angetastet.%n%nMeist ist das Verzeichnis schreibgeschützt oder das Spiel läuft noch.
german.ReinstallCaption=Das Spiel ist hier bereits installiert
german.ReinstallDescription=Was soll damit geschehen?
german.ReinstallText=Das Spiel liegt bereits in:%n%n      %1%n%nEine Aktualisierung bringt die neuen Patches und lässt alles Übrige, wie es ist: Ihre Spielstände, Ihre Einstellungen, Ihre Steuerung und Ihre umgewandelten Filme. Die CD brauchen Sie dafür nicht.%n%nDie anderen Möglichkeiten installieren das Spiel erneut von der CD. Nur bei einem frischen Verzeichnis wissen Sie, was darin ist. Das hilft, wenn dort Patches aus anderer Quelle liegen.
german.ReinstallTextParts=In diesem Verzeichnis liegt bereits eine Installation:%n%n      %1%n%nDort fehlen Teile des Spiels. Es kann deshalb nicht aktualisiert werden und muss von der CD installiert werden.%n%nDort können Patches aus anderer Quelle liegen. Die benutzen oft dieselben Dateinamen wie unsere. Dann werden unsere zwar installiert, laufen aber nie. Nur bei einem frischen Verzeichnis wissen Sie, was darin ist. Ihre Spielstände und Einstellungen bleiben in beiden Fällen erhalten.
german.ReinstallUpdate=Die Patches aktualisieren und alles Übrige behalten, ohne CD (empfohlen)
german.ReinstallClean=Zuerst löschen, dann frisch von der CD installieren
german.ReinstallOver=Von der CD darüber installieren und alles Vorhandene stehen lassen
german.ReinstallElsewhere=Stattdessen in ein anderes Verzeichnis installieren
german.ReinstallBrowse=Wählen Sie das Verzeichnis, in das installiert werden soll
german.RemoveFailed=Die Installation in %1 konnte nicht gelöscht werden.%n%nEs wurde nichts installiert und Ihre Spielstände sind unberührt.%n%nMeist läuft das Spiel noch. Beenden Sie es und starten Sie erneut.
german.ConfirmClean=Der gesamte Inhalt dieses Verzeichnisses wird gelöscht:%n%n      %1%n%nAufbewahrt und danach zurückgelegt: Ihre Spielstände, Ihre Einstellungen in der obi.ini, Ihre gespeicherte Steuerung in der my_controls.ini, Ihre umgewandelten Zwischensequenzen und Ihre jetzigen ini-Dateien mit der Endung .previous.%n%nAlles Übrige ist weg, auch was andere Patches dort abgelegt haben. Das lässt sich nicht rückgängig machen.%n%nVerzeichnis löschen und frisch installieren?
german.WrapperFound=Im Spielverzeichnis liegt bereits ein anderer Grafik-Wrapper:%n%n%1%nZwei Wrapper können nicht nebeneinander arbeiten. Sie benutzen dieselben Dateinamen, das Spiel erreicht also nur einen von beiden und der andere wird nie gefragt. Gemeldet wird das nirgends. Sie bekommen einfach Einstellungen, die nichts bewirken.%n%nDie Installation zuerst löschen und frisch von der CD installieren? Ihre Spielstände, Einstellungen und umgewandelten Filme bleiben erhalten.%n%nBei Nein bleibt alles wie es ist, und unser Grafik-Wrapper kann nicht installiert werden. Wählen Sie ihn auf der nächsten Seite ab, um Ihren zu behalten.
german.WrapperBlocks=Unser Grafik-Wrapper kann nicht über den vorhandenen installiert werden:%n%n%1%nIhn zu ersetzen würde eine funktionierende Einrichtung zerstören, die nicht uns gehört. Es wurde nichts installiert.%n%nGehen Sie eine Seite zurück und wählen Sie den Grafik-Wrapper ab. Oder beenden Sie die Installation, schieben Sie die Datei selbst weg und starten Sie erneut.%n%nAlles Übrige des Patches wird in beiden Fällen installiert.
german.PreserveFailed=Ihre jetzigen ini-Dateien konnten nicht gesichert werden in:%n%n      %1%n%nEs wurde nichts installiert. Diese Fassung ersetzt sie durch ihre eigenen und legt Ihre mit der Endung .previous daneben. Deshalb bricht sie ab, statt eine Datei zu überschreiben, die sie vorher nicht sichern konnte.%n%nMeist ist das Verzeichnis schreibgeschützt oder das Spiel läuft noch.
german.MoviePageCaption=Qualität der Zwischensequenzen
german.MoviePageDescription=Wie die Zwischensequenzen umgewandelt werden sollen
german.MoviePageText=Die Zwischensequenzen liegen in einem Videoformat von 1999 vor. Sie werden jetzt einmalig in ein modernes umgewandelt, das heute flüssig läuft.%n%nEmpfohlen ist die Originalgröße. Mehr Details als diese hatten die Filme nie. Eine größere Auflösung kostet also vor allem Speicherplatz und zeigt Ihnen nichts Zusätzliches.%n%nDas Umwandeln dauert einige Minuten und braucht keine Internetverbindung.
german.MovieOptOriginal=Originalgröße behalten (empfohlen, kleinste Dateien)
german.MovieOpt1080=Auf 1080p vergrößern
german.MovieOpt1440=Auf 1440p vergrößern
german.MovieOpt2160=Auf 4K vergrößern (deutlich größere Dateien, nicht mehr Details)
german.MovieOptLater=Jetzt nicht. Ich starte tools\Convert Movies.bat später selbst
german.ScalingPageCaption=Form der Zwischensequenzen
german.ScalingPageDescription=Die Filme sind fast quadratisch, Ihr Bildschirm ist es nicht
german.ScalingPageText=Eines von beiden muss nachgeben.%n%nSie können das jederzeit ändern. Es wird beim Abspielen gelesen und gilt damit auch für Filme, die Sie schon umgewandelt haben.%n%nSpäter finden Sie es in der engine_fixes.ini unter [fmv_player] Scaling.
german.ScalingLetterbox=Ursprüngliche Form behalten, mit schwarzen Balken an den Seiten (empfohlen)
german.ScalingStretch=Den ganzen Bildschirm füllen. Es wird nichts abgeschnitten, Gesichter werden etwas breiter
german.FpsPageCaption=Bildrate
german.FpsPageDescription=Wie viele Bilder pro Sekunde das Spiel zeichnen soll
german.FpsPageText=Ohne Begrenzung zeichnet diese Engine viele Hundert Bilder pro Sekunde. Ihr Bildschirm kann sie nicht zeigen, und es kostet Sie einen voll ausgelasteten Prozessorkern und einen lauten Lüfter.%n%nIhr Bildschirm zeigt Bilder in seiner eigenen Rate, daher wiederholt eine Grenze, die nicht dazu passt, einige Bilder und andere nicht: ein leichtes Ruckeln in allem, was sich bewegt, obwohl die Bildratenanzeige gleichmäßig aussieht. Die erste Option begrenzt das Spiel auf die Rate Ihres Bildschirms, bei jedem Start neu gelesen, und geht in einer Szene, die der Rechner bei dieser Rate nicht schafft, auf die Hälfte oder ein Drittel davon herunter, wo jedes Bild weiterhin gleich oft gezeigt wird, und wieder hinauf, sobald die Szene es zulässt. Die zweite hält die Rate des Bildschirms und ändert sie nie.%n%nSie können dies später im Menü des Spiels ändern oder in der engine_fixes.ini unter [framerate_fix].
german.FpsOptAuto=Automatisch: Bildschirmrate, in schweren Szenen gesenkt (empfohlen)
german.FpsOptMatch=Genau die Rate meines Bildschirms, was immer sie ist
german.FpsUnlimited=Keine Begrenzung, so schnell der Rechner es schafft
german.FpsOwn=Eigene Begrenzung
german.FpsBadValue=Das ist keine gültige Bildrate.%n%nGeben Sie eine ganze Zahl von 0 bis 1000 ein. 0 bedeutet keine Begrenzung.
german.SettingsFailed=Diese Einstellungen konnten nicht in die engine_fixes.ini geschrieben werden:%n%n%1%nAlles ist installiert und das Spiel läuft. Jede Einstellung hat einen sinnvollen Standardwert, es ist also nichts kaputt.%n%nSie können sie selbst in der engine_fixes.ini neben der WMAIN.EXE setzen.
german.ConvertPageCaption=Zwischensequenzen werden umgewandelt
german.ConvertPageDescription=Das geschieht einmalig. Danach spielt das Spiel die umgewandelten Filme.
german.ConvertPreparing=Vorbereitung...
german.StartSizePageCaption=Startauflösung
german.StartSizePageDescription=In welcher Größe das Spiel laufen soll
german.StartSizePageText=Das Spiel merkt sich eine Auflösung in seiner eigenen Einstellungsdatei und startet jedes Mal damit. Hier wird sie festgelegt.%n%nDie Menüs richten sich nach Ihrer Wahl, in jeder Größe, und das übrige Bild ebenso. Es muss nichts vorbereitet und nichts heruntergeladen werden.%n%nSie können die Auflösung später jederzeit im Optionsbildschirm des Spiels oder im OpenPhantom-Entwicklermenü ändern.
german.StartSizeOptScreen=An diesen Bildschirm anpassen, %1 (empfohlen)
german.StartSizeOpt1080=1920 x 1080
german.StartSizeOpt1440=2560 x 1440
german.StartSizeOpt2160=3840 x 2160
german.StartSizeOptOwn=Andere Größe:
german.StartSizeOptLeave=Einstellung unverändert lassen
german.StartSizeBadSize=Geben Sie die Bildschirmgröße als Breite x Höhe an, zum Beispiel 2560x1440. Sie muss zwischen 640x480 und 3840x2160 liegen.
german.OldMenuArtFound=In dieser Installation liegt ein Ordner menu_hd, den eine ältere OpenPhantom-Version angelegt hat, um die Menügrafiken auf der Festplatte zu vergrößern.%n%nEr wird nicht mehr gebraucht. Der Patch vergrößert die Menüs jetzt beim Laden, in der Größe, in der Sie gerade spielen, und der Ordner hält die Menüs auf der einen Auflösung fest, für die er erstellt wurde.%n%nLöschen und den Speicherplatz freigeben?
german.OldMenuArtFailed=Der Ordner menu_hd konnte nicht gelöscht werden. Sie können ihn jederzeit von Hand entfernen; nichts hängt davon ab.
german.ConvertWorking=Zwischensequenzen werden umgewandelt...
german.ConvertDone=Die Zwischensequenzen wurden umgewandelt.%n%n%1%n%nMehr ist nicht nötig. Das Spiel verwendet sie ab sofort.
german.ConvertKept=Die Zwischensequenzen wurden unverändert gelassen.%n%n%1%n%nIm Spielverzeichnis lagen bereits umgewandelte Filme, es wurde also nichts kodiert und die gewählte Größe wurde nicht auf sie angewendet.%n%nUm sie in dieser Größe neu zu erzeugen, löschen Sie den Ordner movies_hd neben dem Spiel und führen Sie tools\Convert Movies.bat aus.
german.ConvertNoFilms=Es gab keine Zwischensequenzen zum Umwandeln.%n%n%1%n%nNeben dem Spiel wurden keine .BIK-Dateien gefunden, es wurde also nichts kodiert.%n%nDas Spiel ist installiert und läuft. Falls Sie Filme erwartet haben, prüfen Sie, ob GAMEDATA\MOVIE sie enthält.
german.ConvertPartly=Es wurden nicht alle Zwischensequenzen umgewandelt.%n%n%1%n%nDas Spiel ist installiert und läuft. Nicht umgewandelte Filme laufen wie bisher.%n%nSie können es jederzeit erneut versuchen mit tools\Convert Movies.bat im Spielverzeichnis.
german.ConvertFailed=Die Zwischensequenzen konnten nicht umgewandelt werden. Der Umwandler endete mit Code %1.%n%nDas Spiel ist installiert und läuft, alle Filme laufen wie bisher.%n%nSie können es jederzeit erneut versuchen mit tools\Convert Movies.bat im Spielverzeichnis.
german.ConvertNoScript=Das Umwandlungswerkzeug wurde nicht gefunden:%n%n      %1%n%nDas Spiel ist installiert und läuft, die Filme laufen wie bisher.
german.RestoreFailed=Ihre Spielstände und Einstellungen wurden gesichert, konnten aber nicht vollständig zurückkopiert werden.%n%nSie liegen noch hier und werden gelöscht, sobald dieses Fenster geschlossen wird:%n%n      %1%n%nKopieren Sie den Inhalt dieses Verzeichnisses ins Spielverzeichnis, bevor Sie die Installation beenden.
german.CarryOverFailed=Ihre Spielstände, Einstellungen und umgewandelten Filme konnten nicht vollständig gesichert werden nach:%n%n      %1%n%nEs wurde nichts installiert und nichts gelöscht. Ihre Installation ist genau wie vorher.%n%nMeist ist das Laufwerk mit dem temporären Verzeichnis voll. Umgewandelte Filme sind Videodateien und brauchen Platz.%n%nSchaffen Sie Platz, oder installieren Sie stattdessen über die vorhandenen Dateien.
german.DinputTaken=Im Spielverzeichnis liegt bereits eine fremde dinput.dll, und der Name dinput_orig.dll ist auch schon belegt:%n%n      %1%n%nDer Patch braucht den ersten Namen und hält die alte Datei unter dem zweiten am Leben. Hier müsste er eine der beiden löschen.%n%nEs wurde nichts installiert. Benennen Sie eine der beiden um oder verschieben Sie sie, dann starten Sie erneut.
german.DiscFound=Die Spiel-CD wurde gefunden. Mit Weiter wird von dort installiert.
german.Expanding=Das Spielarchiv wird von der CD entpackt. Das sind rund 80 MB und kann von einem CD-Laufwerk eine Minute dauern.
german.ExpandFailed=Das Spielarchiv GAMEDATA\GOBS\BIG.Z auf der CD konnte nicht entpackt werden. Das Entpackprogramm endete mit Code %1.%n%nEs wurde nichts installiert. Meist ist die CD zerkratzt oder unlesbar.%n%nEinzelheiten:%n%2

[Code]
{ Windows' own answer to "what kind of drive is this". Inno has no wrapper for it, and the W suffix
  is not optional: the script engine is Unicode and the ANSI entry point would be handed the wrong
  string. }
function GetDriveType(lpRootPathName: String): Cardinal;
  external 'GetDriveTypeW@kernel32.dll stdcall';

{ Inno can set attributes on a file it installs but has nothing that clears one, and clearing is what
  is needed here: every save in the downloaded archive carries the read-only flag, and the game has
  to write to those slots. Same W suffix, same reason. }
function SetFileAttributes(lpFileName: String; dwFileAttributes: Cardinal): Boolean;
  external 'SetFileAttributesW@kernel32.dll stdcall';

function SetEnvironmentVariable(lpName, lpValue: String): Boolean;
  external 'SetEnvironmentVariableW@kernel32.dll stdcall';

{ SM_CXSCREEN and SM_CYSCREEN, for the starting resolution page's first option. Declared here
  with the other imports rather than beside its callers, because an external has to be seen
  first. }
function GetSystemMetrics(nIndex: Integer): Integer;
  external 'GetSystemMetrics@user32.dll stdcall';

const
  DRIVE_REMOVABLE = 2;
  DRIVE_FIXED     = 3;
  DRIVE_CDROM     = 5;

  { The rows of the page that asks what happens to an installation already there. }
  EXISTING_UPDATE    = 0;
  EXISTING_CLEAN     = 1;
  EXISTING_OVER      = 2;
  EXISTING_ELSEWHERE = 3;

var
  DiscPage: TInputDirWizardPage;
  ReinstallPage: TInputOptionWizardPage;
  RescuedFileCount: Integer;

  { MovieTotal is counted from the .bik files before starting, MovieDone comes from the converter's
    one line per movie, and MovieResult is its summary line so the closing message can say what
    happened rather than only that it stopped. }
  MoviePage: TInputOptionWizardPage;
  ConvertPage: TOutputProgressWizardPage;
  MovieTotal, MovieDone: Integer;
  MovieResult: String;

  { The resolution the game is set to start at. It writes one pair of numbers into the game's own
    settings file and converts nothing: the patch sizes the menus from that resolution as it runs. }
  StartSizePage: TInputOptionWizardPage;
  StartSizeEdit: TNewEdit;
  StartSizeFolder: String;   { the folder the page was last preselected for }

  { True when this run found an engine_fixes.ini in the folder. Without it an engine_fixes.ini.previous
    lying there is from some earlier run, and its settings are not the ones last played with. }
  FoundPatchSettings: Boolean;

  { Settled once, before anything is written. From then on the folder answers differently: a game that
    is being installed fresh becomes a whole game part of the way through the file rows. }
  RunIsSettled, RunIsUpdate: Boolean;

  { True when the audio wrapper was there before this run. }
  HadSoundWrapper: Boolean;

  { True when the last run put the chapter saves here. Asked before anything is written, because Setup
    replaces its own record of the last run before the saves are copied. }
  HadCompleteSaves: Boolean;

  { True while the component page shows what the last run left out. }
  ShowsLastChoice: Boolean;

  { True when an earlier run gave D-pad up back under Wine. Read before anything is installed,
    because Setup writes this run's own mark before the settings are touched. }
  DpadUpGivenBack: Boolean;

  { Both are written into engine_fixes.ini after it has been installed, because the row that installs
    it replaces the file. }
  ScalingPage: TInputOptionWizardPage;
  FpsPage: TInputOptionWizardPage;
  FpsEdit: TNewEdit;

{ Two answers in this file are lists of file names for a person to read, and empty means nothing to
  report. These three build them. }

{ One line of such a list. }
procedure AddName(const Name: String; var List: String);
begin
  List := List + Name + #13#10;
end;

{ Names the file when it IS there. Used for slots a stranger may be occupying. }
procedure AddIfPresent(const Base, Name: String; var List: String);
begin
  if FileExists(Base + Name) then
    AddName(Name, List);
end;

{ Names the file when it is NOT there. Used for things that have to be there. }
procedure AddIfMissing(const Base, Name: String; var List: String);
begin
  if not FileExists(Base + Name) then
    AddName(Name, List);
end;

{ The five landmarks of a genuine disc. BIG.Z is listed although nothing is copied from it: an
  installed game has the expanded big.lab and no BIG.Z, so this is what tells a disc from somebody
  else's installation.

  INSTALL is a folder, so that row is not AddIfMissing. }
function MissingDiscParts(const Root: String): String;
var
  Base: String;
begin
  Result := '';
  Base := AddBackslash(Root);

  AddIfMissing(Base, 'TPM.EXE',                   Result);
  AddIfMissing(Base, 'GAMEDATA\BIN\WMAIN.EXE',    Result);
  AddIfMissing(Base, 'GAMEDATA\GOBS\LOCALIZE.LAB', Result);
  AddIfMissing(Base, 'GAMEDATA\GOBS\BIG.Z',       Result);

  if not DirExists(Base + 'INSTALL') then
    AddName('INSTALL\', Result);
end;

{ One custom message with its single argument filled in. Thirteen of the fourteen messages in this
  file take exactly one, so that is the shape worth a name; the one that takes two is written out
  where it is used. }
function UserMessage(const Name, Argument: String): String;
begin
  Result := FmtMessage(ExpandConstant('{cm:' + Name + '}'), [Argument]);
end;

{ The primary display, in pixels, for the starting resolution page's first option.

  SM_CXSCREEN and SM_CYSCREEN, which are the PRIMARY monitor rather than the whole desktop, and that
  is the wanted answer: the game runs on one monitor. They are also the values Windows reports after
  DPI virtualisation, and since Setup is not marked DPI aware, a scaled desktop reports the scaled
  size. That is still the size the game will be asked to fill, so it is still the right number. }
{ True when this Setup is running under Wine, which includes Proton and Lutris.

  The registry key is Wine's own and has been there for the life of the project: Wine creates it and
  Windows never does. The game's own DLLs ask ntdll for wine_get_version instead, which is a better
  question, but Inno's [Code] cannot call an export by address and this answer is good enough for
  the one thing it decides here.

  It decides one thing, GivesDpadUpBack. An earlier version of this function skipped both
  conversion pages under Wine, because both converters were PowerShell and Wine ships none; that is
  gone, because the converter is now a native executable Wine runs exactly as Windows does. }
function RunningUnderWine: Boolean;
begin
  Result := RegKeyExists(HKEY_CURRENT_USER, 'Software\Wine') or
            RegKeyExists(HKEY_LOCAL_MACHINE, 'Software\Wine');
end;

function ScreenWidth: Integer;
begin
  Result := GetSystemMetrics(0);
end;

function ScreenHeight: Integer;
begin
  Result := GetSystemMetrics(1);
end;

function ScreenSizeText: String;
begin
  Result := IntToStr(ScreenWidth) + ' x ' + IntToStr(ScreenHeight);
end;

{ "1920x1080" and the handful of ways somebody will actually type it, into a pair of numbers, or
  0x0 when it is not a size at all. The separator is anything that is not a digit, so 1920 x 1080,
  1920*1080 and 1920,1080 all read the same; nobody should have to guess which one is wanted. }
procedure ParseSize(const S: String; var W, H: Integer);
var
  I: Integer;
  Digits, Second: String;
  Seen: Boolean;
begin
  W := 0;
  H := 0;
  Digits := '';
  Second := '';
  Seen := False;

  for I := 1 to Length(S) do begin
    if (S[I] >= '0') and (S[I] <= '9') then begin
      if Seen then
        Second := Second + S[I]
      else
        Digits := Digits + S[I];
    end else if Digits <> '' then
      Seen := True;
  end;

  W := StrToIntDef(Digits, 0);
  H := StrToIntDef(Second, 0);
  if (W <= 0) or (H <= 0) then begin
    W := 0;
    H := 0;
  end;
end;




{ Used by every external Source above. Inno asks for it once while it works out how much has to be
  copied, and again for each file. }
function DiscPath(Param: String): String;
begin
  Result := RemoveBackslashUnlessRoot(DiscPage.Values[0]);
end;

{ The root of the first drive holding the game, or ''. Optical drives first, since a mounted image is
  one of those too, then fixed and removable ones but only at their root: searching whole drives takes
  minutes and this runs while the user waits.

  Network drives are skipped. A disconnected one blocks for seconds per probe. }
function FindGameDisc: String;
var
  Pass: Integer;
  Letter: Integer;
  Root: String;
  Kind: Cardinal;
begin
  Result := '';
  for Pass := 0 to 1 do begin
    for Letter := Ord('A') to Ord('Z') do begin
      Root := Chr(Letter) + ':\';
      Kind := GetDriveType(Root);

      { Pass 0 is DRIVE_CDROM, pass 1 is DRIVE_REMOVABLE and DRIVE_FIXED. }
      if ((Pass = 0) and (Kind = DRIVE_CDROM)) or
         ((Pass = 1) and ((Kind = DRIVE_REMOVABLE) or (Kind = DRIVE_FIXED))) then begin
        if MissingDiscParts(Root) = '' then begin
          Result := Root;
          Exit;
        end;
      end;
    end;
  end;
end;

{ Typing in the box ticks the option it belongs to. Without this a player types a number, leaves the
  option alone, and is quietly given the preselected 100 instead of what they typed.

  The other direction is not wired, on purpose: it would depend on the list raising an
  event for a radio selection, and if it did not the box would sit disabled and the whole option
  would be unreachable. This way the box always works. }
procedure FpsEditChanged(Sender: TObject);
begin
  FpsPage.SelectedValueIndex := 3;
end;

{ Typing in the box picks the row it sits on, so nobody fills it in and then wonders why their size
  was ignored. Same reasoning as FpsEditChanged, and the row index is the one below the presets. }
procedure StartSizeEditChanged(Sender: TObject);
begin
  StartSizePage.SelectedValueIndex := 4;
end;


procedure InitializeWizard;
var
  Found: String;
begin
  { Only shown when the target folder already holds a game; see ShouldSkipPage. Before the
    disc page, because an update does not need the disc. }
  ReinstallPage := CreateInputOptionPage(
    wpSelectDir,
    ExpandConstant('{cm:ReinstallCaption}'),
    ExpandConstant('{cm:ReinstallDescription}'),
    '',
    True,
    False);
  ReinstallPage.Add(ExpandConstant('{cm:ReinstallUpdate}'));
  ReinstallPage.Add(ExpandConstant('{cm:ReinstallClean}'));
  ReinstallPage.Add(ExpandConstant('{cm:ReinstallOver}'));
  ReinstallPage.Add(ExpandConstant('{cm:ReinstallElsewhere}'));
  ReinstallPage.SelectedValueIndex := EXISTING_UPDATE;

  DiscPage := CreateInputDirPage(
    ReinstallPage.ID,
    ExpandConstant('{cm:DiscPageCaption}'),
    ExpandConstant('{cm:DiscPageDescription}'),
    ExpandConstant('{cm:DiscPageText}'),
    False,
    '');
  DiscPage.Add(ExpandConstant('{cm:DiscPageLabel}'));

  { The original size is preselected because upscaling a 1999 Bink source adds no detail and spends
    the space on compression artefacts. The larger sizes are offered anyway. }
  MoviePage := CreateInputOptionPage(
    wpSelectComponents,
    ExpandConstant('{cm:MoviePageCaption}'),
    ExpandConstant('{cm:MoviePageDescription}'),
    ExpandConstant('{cm:MoviePageText}'),
    True,
    False);
  MoviePage.Add(ExpandConstant('{cm:MovieOptOriginal}'));
  MoviePage.Add(ExpandConstant('{cm:MovieOpt1080}'));
  MoviePage.Add(ExpandConstant('{cm:MovieOpt1440}'));
  MoviePage.Add(ExpandConstant('{cm:MovieOpt2160}'));
  MoviePage.Add(ExpandConstant('{cm:MovieOptLater}'));
  MoviePage.SelectedValueIndex := 0;

  { Letterbox first and preselected, because it is the answer that shows the movie the shape it was
    made in. Stretch is offered rather than hidden: on a wide screen some people would rather have no
    bars than correct faces, a taste rather than a mistake. }
  ScalingPage := CreateInputOptionPage(
    MoviePage.ID,
    ExpandConstant('{cm:ScalingPageCaption}'),
    ExpandConstant('{cm:ScalingPageDescription}'),
    ExpandConstant('{cm:ScalingPageText}'),
    True,
    False);
  ScalingPage.Add(ExpandConstant('{cm:ScalingLetterbox}'));
  ScalingPage.Add(ExpandConstant('{cm:ScalingStretch}'));
  ScalingPage.SelectedValueIndex := 0;

  { The frame rate cap. Three answers that name no number and a box to type any other, because the
    useful values are not a list: a player with a 165 Hz screen wants 165 and nobody can enumerate
    that. }
  FpsPage := CreateInputOptionPage(
    ScalingPage.ID,
    ExpandConstant('{cm:FpsPageCaption}'),
    ExpandConstant('{cm:FpsPageDescription}'),
    ExpandConstant('{cm:FpsPageText}'),
    True,
    False);
  { The row height is set rather than measured, because the box below is placed on a row of this list
    and a guessed height would put it between two of them. }
  FpsPage.CheckListBox.MinItemHeight := ScaleY(18);

  { The first two rows name no number, and reading one off the screen here was built and then
    taken out again. A rate read at install time is written to a file and goes stale: the
    machine gains a second screen, the game is moved to a television, the player changes the
    mode. The patch reads the rate every time the game starts, so the rows that ask it to are
    worth more than a row that guesses once. The two differ in one key: the first leaves the
    fraction automatic, so a heavy scene steps the cap down to a half or a third of the refresh
    and back; the second pins the fraction at the whole rate, for the player who wants the cap
    to stop deciding. Both are one row in the game's own menu. }
  FpsPage.Add(ExpandConstant('{cm:FpsOptAuto}'));
  FpsPage.Add(ExpandConstant('{cm:FpsOptMatch}'));
  FpsPage.Add(ExpandConstant('{cm:FpsUnlimited}'));
  FpsPage.Add(ExpandConstant('{cm:FpsOwn}'));
  FpsPage.SelectedValueIndex := 0;

  FpsPage.CheckListBox.Height := ScaleY(76);

  { On the fourth row and to the right of its label, so it reads as part of that option rather than
    as a separate question. The offset clears the longest label in either language with room to
    spare; the two are not measured against each other, so leave a gap when changing the text. }
  FpsEdit := TNewEdit.Create(FpsPage);
  FpsEdit.Parent := FpsPage.Surface;
  FpsEdit.Left := FpsPage.CheckListBox.Left + ScaleX(145);
  FpsEdit.Top := FpsPage.CheckListBox.Top + ScaleY(18) * 3 - ScaleY(2);
  FpsEdit.Width := ScaleX(56);
  FpsEdit.Text := '120';

  { Assigned after the text above, so filling in the default does not tick the option. }
  FpsEdit.OnChange := @FpsEditChanged;

  { The player's own screen is preselected for a new installation, because it is what almost
    everybody wants and there is no reason to make somebody read their own resolution off a label.
    The fixed sizes below it are for setting up on one machine and playing on another. A folder
    that already has a resolution of the player's starts on the last row instead, see
    PreselectStartSize. }
  StartSizePage := CreateInputOptionPage(
    FpsPage.ID,
    ExpandConstant('{cm:StartSizePageCaption}'),
    ExpandConstant('{cm:StartSizePageDescription}'),
    ExpandConstant('{cm:StartSizePageText}'),
    True,
    False);
  StartSizePage.Add(FmtMessage(ExpandConstant('{cm:StartSizeOptScreen}'), [ScreenSizeText]));
  StartSizePage.Add(ExpandConstant('{cm:StartSizeOpt1080}'));
  StartSizePage.Add(ExpandConstant('{cm:StartSizeOpt1440}'));
  StartSizePage.Add(ExpandConstant('{cm:StartSizeOpt2160}'));
  StartSizePage.Add(ExpandConstant('{cm:StartSizeOptOwn}'));
  StartSizePage.Add(ExpandConstant('{cm:StartSizeOptLeave}'));
  StartSizePage.SelectedValueIndex := 0;

  { An ultrawide is not on the list above and never will be: there are too many shapes to enumerate,
    and the box below takes any of them. The row height is set rather than measured, because that
    box sits ON one of these rows and a guessed height would put it between two of them. }
  StartSizePage.CheckListBox.MinItemHeight := ScaleY(18);
  StartSizePage.CheckListBox.Height := ScaleY(6 * 18);

  StartSizeEdit := TNewEdit.Create(StartSizePage);
  StartSizeEdit.Parent := StartSizePage.Surface;
  StartSizeEdit.Left := StartSizePage.CheckListBox.Left + ScaleX(110);
  StartSizeEdit.Top := StartSizePage.CheckListBox.Top + ScaleY(18) * 4 - ScaleY(2);
  StartSizeEdit.Width := ScaleX(90);
  StartSizeEdit.Text := IntToStr(ScreenWidth) + 'x' + IntToStr(ScreenHeight);

  { Assigned after the text above, so filling in the default does not tick the option. }
  StartSizeEdit.OnChange := @StartSizeEditChanged;

  ConvertPage := CreateOutputProgressPage(
    ExpandConstant('{cm:ConvertPageCaption}'),
    ExpandConstant('{cm:ConvertPageDescription}'));

  Found := FindGameDisc;
  if Found <> '' then
    DiscPage.Values[0] := Found
  else
    { Nothing found: the folder the installer was started from is the next likeliest place, an
      installer copied onto the disc, or sitting beside a mounted image. }
    DiscPage.Values[0] := ExpandConstant('{src}');
end;

{ The disc is searched for again on the way in, because the commonest reason for not finding one at
  startup is that it had not been put in yet. Only a value that does not currently validate is
  replaced, so a path the user typed is never overwritten by a guess. }
{ A folder holding WMAIN.EXE is a game installation. That is the whole test, and it is deliberately
  not the registry: a folder left behind by an installer that no longer has a registry entry is
  still a folder we would install on top of. }
function GameIsInstalledAt(const Dir: String): Boolean;
begin
  Result := FileExists(AddBackslash(Dir) + 'WMAIN.EXE');
end;

{ A folder with the whole game in it, so that the patches are all it can be missing. The archive and
  the data tree are what the disc is needed for. }
function WholeGameIsAt(const Dir: String): Boolean;
var
  Base: String;
begin
  Base := AddBackslash(Dir);
  Result := GameIsInstalledAt(Dir) and FileExists(Base + 'big.lab') and
            FileExists(Base + 'LOCALIZE.LAB') and DirExists(Base + 'GAMEDATA');
end;

{ True when this run writes the patches and nothing else. }
function UpdatesOnly: Boolean;
begin
  if RunIsSettled then
    Result := RunIsUpdate
  else
    Result := (ReinstallPage.SelectedValueIndex = EXISTING_UPDATE) and
              WholeGameIsAt(ExpandConstant('{app}'));
end;

{ The Check on every file row that comes off the disc. }
function ReadsDisc: Boolean;
begin
  Result := not UpdatesOnly;
end;

{ True when this run carries the player's settings over, so nothing is asked that they already
  answered. A game that never had the patches has no settings of theirs, and is asked. }
function KeepsSettings: Boolean;
begin
  if RunIsSettled then
    Result := RunIsUpdate and FoundPatchSettings
  else
    Result := UpdatesOnly and FileExists(ExpandConstant('{app}\engine_fixes.ini'));
end;

{ True when an update finds films that were converted before. A MovieDirectory of the player's own
  counts without a look inside: whoever set it has arranged their films by hand. }
function KeepsFilms: Boolean;
var
  Rec: TFindRec;
  Folder: String;
begin
  Result := False;
  if not KeepsSettings then
    Exit;

  Folder := GetIniString('fmv_player', 'MovieDirectory', 'movies_hd',
                         ExpandConstant('{app}\engine_fixes.ini'));
  if CompareText(Folder, 'movies_hd') <> 0 then
    Result := True
  else if FindFirst(ExpandConstant('{app}\movies_hd\*.mp4'), Rec) then begin
    FindClose(Rec);
    Result := True;
  end;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if PageID = ReinstallPage.ID then
    Result := not GameIsInstalledAt(ExpandConstant('{app}'))
  else if PageID = DiscPage.ID then
    Result := UpdatesOnly
  else if PageID = MoviePage.ID then
    Result := KeepsFilms or not WizardIsComponentSelected('patch\fmv_player')
  else if PageID = ScalingPage.ID then
    { Asked whenever the player is installed, including when nothing is being converted now: the
      setting is read at playback, so it applies to files converted later or by hand. }
    Result := KeepsSettings or not WizardIsComponentSelected('patch\fmv_player')
  else if PageID = FpsPage.ID then
    Result := KeepsSettings or not WizardIsComponentSelected('patch\framerate_fix')
  else if PageID = StartSizePage.ID then
    Result := KeepsSettings or not WizardIsComponentSelected('patch\enhanced_resolution');
end;

{ The first row is an update only where there is a whole game. Anywhere else it is out of reach on the
  page, and a silent run that never saw the page takes the clean installation it always took. }
function WantsCleanReinstall: Boolean;
begin
  Result := GameIsInstalledAt(ExpandConstant('{app}')) and (not UpdatesOnly) and
            (ReinstallPage.SelectedValueIndex <> EXISTING_OVER);
end;

{ What the last run in this folder left in Windows' own list of programs, or '' for another folder's.
  Inno writes these values itself. }
function LastRunValue(const Name: String): String;
var
  Key, Folder: String;
begin
  Result := '';
  { The setup section doubles the opening brace, and the key has one. }
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' +
         Copy('{#SetupSetting("AppId")}', 2, 100) + '_is1';
  if not RegQueryStringValue(HKEY_AUTO, Key, 'Inno Setup: App Path', Folder) then
    Exit;
  if CompareText(RemoveBackslashUnlessRoot(Folder),
                 RemoveBackslashUnlessRoot(ExpandConstant('{app}'))) = 0 then
    RegQueryStringValue(HKEY_AUTO, Key, 'Inno Setup: ' + Name, Result);
end;

{ True when Name stands in a list of components as Inno keeps it. }
function ListHas(const List, Name: String): Boolean;
begin
  Result := Pos(',' + Lowercase(Name) + ',', ',' + Lowercase(List) + ',') > 0;
end;

{ Unticks, for an update, what the player left out last time. A component that is new since then stands
  in neither of the two lists and stays ticked, so an update brings it in.

  Somebody who left the whole patch out last time and now asks for an update wants the patch. }
procedure ShowLastChoice;
var
  Rest, Names: String;
  Split: Integer;
begin
  Rest := LastRunValue('Deselected Components');
  if (Rest = '') or ListHas(Rest, 'patch') then
    Exit;

  Names := '';
  Rest := Rest + ',';
  while Rest <> '' do begin
    Split := Pos(',', Rest);
    if Split > 1 then begin
      if Names <> '' then
        Names := Names + ',';
      Names := Names + '!' + Copy(Rest, 1, Split - 1);
    end;
    Rest := Copy(Rest, Split + 1, Length(Rest));
  end;
  WizardSelectComponents(Names);
  ShowsLastChoice := True;
  Log('update: left out as last time: ' + Names);
end;

{ And back to everything when the player returns and picks another way. }
procedure ForgetLastChoice;
begin
  if ShowsLastChoice then
    WizardSelectComponents('*patch,complete_saves');
  ShowsLastChoice := False;
end;

{ True when the file contains Marker. }
function FileContainsMarker(const FileName, Marker: String): Boolean;
var
  Data: AnsiString;
begin
  Result := False;
  if LoadStringFromFile(FileName, Data) then
    Result := Pos(Marker, Data) > 0;
end;

{ Three libraries here answer to a name somebody else may also be using. Each is identified by a
  string its own binary carries and the library it displaces does not, checked against that other
  library in every case.

    dinput.dll    OpenPhantom     our loader
    ddraw.dll     dxwrapper       the graphics wrapper
    dsound.dll    DSOAL           the audio wrapper

  winmm.dll is deliberately not among them. A controller wrapper used to be installed under that
  name; this installer no longer installs a controller wrapper at all, because controller_input.dll,
  part of the patch, reads a pad directly and needs no wrapper. RetireOldControllerWrapper below
  still moves aside what a much older release left under that name, checked by its own literal
  marker string rather than through SlotMarker.

  Do not turn this round into a search for other projects' names: our own dxwrapper.dll contains the
  strings dgVoodoo and DDrawCompat because it recognises them at run time.

  An unknown slot gives an empty marker, which the caller reads as not ours. }
function SlotMarker(const SlotName: String): String;
begin
  if SlotName = 'dinput.dll' then
    Result := 'OpenPhantom'
  else if SlotName = 'ddraw.dll' then
    Result := 'dxwrapper'
  else if SlotName = 'dsound.dll' then
    Result := 'DSOAL'
  else
    Result := '';
end;

{ True when the file sitting in a contested slot is the one this installer puts there. }
function SlotHoldsOurFile(const Dir, SlotName: String): Boolean;
var
  Marker: String;
begin
  Marker := SlotMarker(SlotName);
  Result := (Marker <> '') and FileContainsMarker(AddBackslash(Dir) + SlotName, Marker);
end;

{ The files that mean a graphics wrapper other than ours is installed, one per line, or '' when the
  folder is clear.

  ddraw.dll is a slot we contest, so its content decides. The rest are names this installer never
  writes under any component, so for those the name is the evidence.

  Two wrappers in one folder compete for the same entry points and the loser is never asked, so the
  symptom is a setting with no effect and nothing reporting a conflict. }
function ForeignWrapperFiles(const Dir: String): String;
var
  Base: String;
begin
  Result := '';
  Base := AddBackslash(Dir);

  if FileExists(Base + 'ddraw.dll') and not SlotHoldsOurFile(Dir, 'ddraw.dll') then
    AddName('ddraw.dll', Result);

  AddIfPresent(Base, 'd3d8.dll',        Result);
  AddIfPresent(Base, 'd3d9.dll',        Result);
  AddIfPresent(Base, 'd3dimm.dll',      Result);
  AddIfPresent(Base, 'wined3d.dll',     Result);
  AddIfPresent(Base, 'dgVoodoo.conf',   Result);
  AddIfPresent(Base, 'dgVoodooCpl.exe', Result);
  AddIfPresent(Base, 'ddraw.ini',       Result);
end;

{ Starts the resolution page on "Leave the setting as it is" when the game in this folder already has
  a resolution of the player's, so a reinstall that is clicked through keeps it. 640x480 is the
  engine's own start and counts as none.

  Once per folder, so an answer given on the page is still there when somebody comes back to it. }
procedure PreselectStartSize;
var
  Ini: String;
begin
  if CompareText(StartSizeFolder, ExpandConstant('{app}')) = 0 then
    Exit;
  StartSizeFolder := ExpandConstant('{app}');

  Ini := StartSizeFolder + '\obi.ini';
  if (GetIniInt('options', 'screen_width', 0, 0, 65535, Ini) > 640) and
     (GetIniInt('options', 'screen_height', 0, 0, 65535, Ini) > 480) then
    StartSizePage.SelectedValueIndex := 5
  else
    StartSizePage.SelectedValueIndex := 0;
end;

{ Fills in the page for the folder it is about, which is only known once the directory page has been
  passed. }
procedure RefreshReinstallPage;
var
  Dir: String;
  Shown: String;
  Whole: Boolean;
  Below: Integer;
begin
  Dir := WizardDirValue;
  Whole := WholeGameIsAt(Dir);

  { A long path is shortened in the middle, so that it takes one line and the height below is right. }
  Shown := MinimizePathName(
    Dir, ReinstallPage.SubCaptionLabel.Font, ReinstallPage.SurfaceWidth - ScaleX(48));
  if Whole then
    ReinstallPage.SubCaptionLabel.Caption := UserMessage('ReinstallText', Shown)
  else
    ReinstallPage.SubCaptionLabel.Caption := UserMessage('ReinstallTextParts', Shown);

  { The page was made with no text, so its label is one line high. It grows to fit what it says now,
    and the choices go below it. }
  ReinstallPage.SubCaptionLabel.AdjustHeight;
  Below := ReinstallPage.SubCaptionLabel.Top + ReinstallPage.SubCaptionLabel.Height + ScaleY(12);
  ReinstallPage.CheckListBox.Top := Below;
  ReinstallPage.CheckListBox.Height := ReinstallPage.SurfaceHeight - Below;

  ReinstallPage.CheckListBox.ItemEnabled[EXISTING_UPDATE] := Whole;
  if (not Whole) and (ReinstallPage.SelectedValueIndex = EXISTING_UPDATE) then
    ReinstallPage.SelectedValueIndex := EXISTING_CLEAN;
end;

procedure CurPageChanged(CurPageID: Integer);
var
  Found: String;
begin
  if CurPageID = StartSizePage.ID then begin
    PreselectStartSize;
    Exit;
  end;

  if CurPageID = ReinstallPage.ID then begin
    RefreshReinstallPage;
    Exit;
  end;

  if CurPageID <> DiscPage.ID then
    Exit;

  if MissingDiscParts(DiscPage.Values[0]) <> '' then begin
    Found := FindGameDisc;
    if Found <> '' then
      DiscPage.Values[0] := Found;
  end;

  if MissingDiscParts(DiscPage.Values[0]) = '' then
    WizardForm.PageDescriptionLabel.Caption := ExpandConstant('{cm:DiscFound}')
  else
    WizardForm.PageDescriptionLabel.Caption := ExpandConstant('{cm:DiscPageDescription}');
end;

{ True when the disc's WMAIN.EXE was run through Petite, a packer that names a section of the program
  after itself. The patches find the engine by the bytes of its code, and in a packed program there
  are none to find. The Italian release is one. Only the packer is asked about: another pressing
  whose program is merely a different size may patch well, and gets no warning. The section names
  stand in the first kilobyte. }
function GameIsPacked(const Root: String): Boolean;
var
  Data: AnsiString;
begin
  Result := False;
  if LoadStringFromFile(AddBackslash(Root) + 'GAMEDATA\BIN\WMAIN.EXE', Data) then
    Result := Pos('.petite', Copy(Data, 1, 1024)) > 0;
end;

{ Leaving the disc page. Naming what is missing rather than saying the folder is wrong: on a disc
  that is merely the wrong pressing, that is the difference between a report and a shrug. }
function DiscPageAccepted: Boolean;
var
  Missing: String;
begin
  Result := True;
  Missing := MissingDiscParts(DiscPage.Values[0]);
  if Missing = '' then begin
    if GameIsPacked(DiscPage.Values[0]) then
      Result := MsgBox(ExpandConstant('{cm:PackedGame}'), mbError, MB_YESNO or MB_DEFBUTTON2) = IDYES;
    Exit;
  end;

  MsgBox(UserMessage('NotADisc', Missing), mbError, MB_OK);
  Result := False;
end;

{ The word the movie player reads for the shape it draws in. Its own function so that the two places
  that care, the page and the writer, cannot disagree about which index means what. }
function ChosenMovieScaling: String;
begin
  if ScalingPage.SelectedValueIndex = 1 then
    Result := 'stretch'
  else
    Result := 'letterbox';
end;

{ The cap as the ini spells it, or '' when what was typed is not one. 0 is a real answer meaning no
  limit, so nothing chosen cannot be reported as 0. Above the documented ceiling it is refused rather
  than clamped. }
function ChosenTargetFps: String;
var
  Typed: Integer;
begin
  case FpsPage.SelectedValueIndex of
    { Following the screen is a key of its own, and the cap under it is left at no limit:
      that is what the player falls back to if they ever turn the following off. }
    0: Result := '0';
    1: Result := '0';
    2: Result := '0';   { no limit }
  else
    begin
      Result := '';
      Typed := StrToIntDef(Trim(FpsEdit.Text), -1);
      if (Typed >= 0) and (Typed <= 1000) then
        Result := IntToStr(Typed);
    end;
  end;
end;

{ Whether the patch follows the screen rather than the number above. A function of its own
  rather than the page read twice, so the keys cannot come from different readings of the same
  list. }
function ChosenMatchRefresh: String;
begin
  if FpsPage.SelectedValueIndex <= 1 then
    Result := '1'
  else
    Result := '0';
end;

{ Which fraction of the screen's rate the cap sits at while it follows the screen: 0 lets the patch
  step down and back as a scene needs, 1 pins the whole rate. The other two rows do not follow the
  screen, so the fraction is idle there and is written as automatic, the value that is right if
  the player later turns the following on from the game's own menu. }
function ChosenRefreshDivisor: String;
begin
  if FpsPage.SelectedValueIndex = 1 then
    Result := '1'
  else
    Result := '0';
end;

{ Leaving the frame rate page. Only the typed answer can be wrong, and it is caught here rather than
  at the end, because here the box is still in front of the person who filled it in. }
function FpsPageAccepted: Boolean;
begin
  Result := ChosenTargetFps <> '';
  if not Result then
    MsgBox(ExpandConstant('{cm:FpsBadValue}'), mbError, MB_OK);
end;

{ The last option. Picks a new target folder and writes it back into the directory page's edit,
  which is where the app constant is read from for the rest of the wizard, so nothing else has to
  know the folder changed.

  Cancelling the browser leaves the page up rather than falling through to one of the other two: the
  player asked to install somewhere else and has not said where yet.

  A folder that also holds a game puts the same question again about that folder, so the
  page is left up and the caption refreshed. Otherwise the choice is reset to the recommended one,
  so a later pass over this page does not start on an option that has already been acted on. }
function ChooseDifferentFolder: Boolean;
var
  Dir: String;
begin
  Dir := ExpandConstant('{app}');
  Result := BrowseForFolder(ExpandConstant('{cm:ReinstallBrowse}'), Dir, True);
  if not Result then
    Exit;

  WizardForm.DirEdit.Text := RemoveBackslashUnlessRoot(Dir);

  if GameIsInstalledAt(Dir) then begin
    ReinstallPage.SelectedValueIndex := EXISTING_UPDATE;
    RefreshReinstallPage;
    Result := False;
  end
  else
    ReinstallPage.SelectedValueIndex := EXISTING_UPDATE;
end;

{ Leaving the reinstall page. The foreign wrapper is raised here because this is where the reinstall
  decision is made, so answering the question changes it. Only asked of somebody who keeps the existing
  files, by an update or by installing over them; a clean reinstall removes the stranger anyway.

  No is taken at face value. The same stranger is refused again at the ready page if our wrapper is
  still ticked by then. }
function ReinstallPageAccepted: Boolean;
var
  Foreign: String;
begin
  Result := True;

  ForgetLastChoice;
  if ReinstallPage.SelectedValueIndex = EXISTING_ELSEWHERE then begin
    Result := ChooseDifferentFolder;
    Exit;
  end;

  if ReinstallPage.SelectedValueIndex = EXISTING_CLEAN then
    Exit;

  Foreign := ForeignWrapperFiles(ExpandConstant('{app}'));
  if Foreign <> '' then
    if MsgBox(UserMessage('WrapperFound', Foreign),
              mbConfirmation, MB_YESNO) = IDYES then
      ReinstallPage.SelectedValueIndex := EXISTING_CLEAN;

  if UpdatesOnly then
    ShowLastChoice;
end;

{ Leaving the last page. The first point where both the reinstall choice and the ticked components
  are known, and the last where the player can still go back.

  The deletion is confirmed rather than announced, because a preselected radio button is not consent
  to deleting a folder. The wrapper is refused rather than asked about, because by here the answer
  could no longer change anything. }
function ReadyPageAccepted: Boolean;
var
  Foreign: String;
begin
  Result := True;

  if WantsCleanReinstall then begin
    Result := MsgBox(UserMessage('ConfirmClean', ExpandConstant('{app}')),
                     mbConfirmation, MB_YESNO) = IDYES;
    if not Result then
      Exit;
  end;

  { A fresh installation removes any stranger in the wrapper slot along with everything else, so the
    refusal below has nothing to refuse. }
  if WantsCleanReinstall then
    Exit;

  if not WizardIsComponentSelected('patch\wrapper') then
    Exit;

  Foreign := ForeignWrapperFiles(ExpandConstant('{app}'));
  if Foreign = '' then
    Exit;

  MsgBox(UserMessage('WrapperBlocks', Foreign), mbError, MB_OK);
  Result := False;
end;

{ Leaving the starting resolution page. Only the typed answer can be wrong, and it is caught here
  rather than at the end, because here the box is still in front of the person who filled it in.

  The ceiling is the engine's, not a preference: the run length encoder writes a literal control word
  as (run and 0xfff) while advancing the output by the whole run, so a canvas wider than 4095 pixels
  corrupts the stream. 4095/640 is 6.398, which 3840 is comfortably inside and 4096 is not. }

function StartSizePageAccepted: Boolean;
var
  W, H: Integer;
begin
  Result := True;
  if StartSizePage.SelectedValueIndex <> 4 then
    Exit;

  ParseSize(StartSizeEdit.Text, W, H);
  Result := (W >= 640) and (H >= 480) and (W <= 3840) and (H <= 2160);
  if not Result then
    MsgBox(ExpandConstant('{cm:StartSizeBadSize}'), mbError, MB_OK);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;

  if CurPageID = DiscPage.ID then
    Result := DiscPageAccepted
  else if CurPageID = ReinstallPage.ID then
    Result := ReinstallPageAccepted
  else if CurPageID = FpsPage.ID then
    Result := FpsPageAccepted
  else if CurPageID = StartSizePage.ID then
    Result := StartSizePageAccepted
  else if CurPageID = wpReady then
    Result := ReadyPageAccepted;
end;

{ big.lab lives inside GAMEDATA\GOBS\BIG.Z, an InstallShield 3 archive using PKWARE implode. Nothing
  on a current Windows expands that and the disc's own 16-bit installer no longer runs, so
  is3_extract does it.

  In PrepareToInstall because this is the last point where returning a message aborts without
  anything having been written. The extractor checks the expanded length against the archive's own
  directory and deletes its output on a mismatch, so exit code 0 means the file is right. }
{ A folder patched before is not a known quantity: another project's wrapper may hold the dinput or
  ddraw name, and older mods may sit in mods\ under names this release no longer uses. Both keep
  working well enough to look installed while doing nothing.

  The player's saves and settings are copied into the temporary folder before anything is deleted and
  copied back after the last file is written. }

{ Copies the files directly inside SourceDir into TargetDir. Found reports how many were there, so a
  caller can tell a complete copy from a partial one; the caller that matters runs immediately before
  the folder it just read is deleted.

  Does not recurse. A SourceDir that is not there reports zero and zero rather than failing. }
function CopyFilesInFolder(const SourceDir, TargetDir: String; var Found: Integer): Integer;
var
  Rec: TFindRec;
begin
  Result := 0;
  Found := 0;
  if not DirExists(SourceDir) then
    Exit;

  if FindFirst(AddBackslash(SourceDir) + '*', Rec) then begin
    try
      repeat
        if (Rec.Attributes and FILE_ATTRIBUTE_DIRECTORY) = 0 then begin
          Found := Found + 1;
          { Deferred until something was actually found, so an empty source folder does not leave
            an empty target folder behind in a freshly laid down installation. }
          if ForceDirectories(TargetDir) then
            if CopyFile(AddBackslash(SourceDir) + Rec.Name,
                        AddBackslash(TargetDir) + Rec.Name, False) then
              Result := Result + 1;
        end;
      until not FindNext(Rec);
    finally
      FindClose(Rec);
    end;
  end;
end;

function CarryOverDir: String;
begin
  Result := ExpandConstant('{tmp}\carryover');
end;

{ One loose file, copied when it is there. Absent is not a failure: none of these files exists in
  every installation.

  Ok is only ever cleared, never set, so a caller can run a list of these and read the answer once at
  the end without a later success hiding an earlier failure. }
procedure CopyOptionalFile(const Source, Target: String; var Copied: Integer; var Ok: Boolean);
begin
  if not FileExists(Source) then
    Exit;

  if CopyFile(Source, Target, False) then
    Copied := Copied + 1
  else
    Ok := False;
end;

{ obi.ini is the game's own settings and goes back as it was, and so does my_controls.ini, the
  controls a player saved from the dev menu.

  The patch configurations come back under a .previous name instead. Each names one section per DLL
  and DLLs are renamed between releases, so a file kept from an older one looks configured and
  behaves like defaults.

  movies_hd is the converted cutscenes: a 110 MB download and a full re-encode, and the one large
  thing carried here. It travels through the temporary folder like everything else, so a clean
  reinstall needs room for a second copy of it. Two limits: MovieDirectory can point somewhere else
  inside the game folder, which is not covered, and the copy does not recurse.

  Returns False when it did not carry everything it found, and the caller stops. This runs
  immediately before the game folder is deleted. }
function BackUpExistingInstall(var RescuedCount: Integer): Boolean;
var
  AppDir, Backup: String;
  Found, Copied: Integer;
begin
  AppDir := AddBackslash(ExpandConstant('{app}'));
  Backup := AddBackslash(CarryOverDir);
  RescuedCount := 0;
  Result := True;

  { The loose files below are copied straight into this folder, so it has to exist first.
    CopyFilesInFolder only creates the subfolder it is given, and only once it has found a file. }
  if not ForceDirectories(RemoveBackslashUnlessRoot(Backup)) then begin
    Result := False;
    Exit;
  end;

  Copied := CopyFilesInFolder(AppDir + 'Save', Backup + 'Save', Found);
  RescuedCount := RescuedCount + Copied;
  if Copied <> Found then
    Result := False;

  Copied := CopyFilesInFolder(AppDir + 'movies_hd', Backup + 'movies_hd', Found);
  RescuedCount := RescuedCount + Copied;
  if Copied <> Found then
    Result := False;

  CopyOptionalFile(AppDir + 'obi.ini',          Backup + 'obi.ini',                   RescuedCount, Result);
  CopyOptionalFile(AppDir + 'my_controls.ini',  Backup + 'my_controls.ini',           RescuedCount, Result);
  CopyOptionalFile(AppDir + 'engine_fixes.ini', Backup + 'engine_fixes.ini.previous', RescuedCount, Result);
  CopyOptionalFile(AppDir + 'dxwrapper.ini',    Backup + 'dxwrapper.ini.previous',    RescuedCount, Result);
end;

{ Guarded twice, because this is the one action in the installer that cannot be taken back: the
  folder must actually hold the game, and it must not be a drive root. }
function RemoveExistingInstall: Boolean;
var
  AppDir: String;
begin
  Result := False;
  AppDir := RemoveBackslashUnlessRoot(ExpandConstant('{app}'));

  if Length(AppDir) < 4 then
    Exit;
  if not GameIsInstalledAt(AppDir) then
    Exit;

  Result := DelTree(AppDir, True, True, True);
end;

{ The way back, and the last time the rescued copies exist: the temporary folder goes when Setup
  closes. A file carried out and not carried back has to reach the player while they can still act. }
function RestoreCarryOver: Boolean;
var
  AppDir, Backup: String;
  Found, Copied, Restored: Integer;
begin
  AppDir := AddBackslash(ExpandConstant('{app}'));
  Backup := AddBackslash(CarryOverDir);
  Result := True;
  Restored := 0;   { counted by the helper, and not wanted here: the way in reports the number }

  Copied := CopyFilesInFolder(Backup + 'Save', AppDir + 'Save', Found);
  if Copied <> Found then
    Result := False;

  Copied := CopyFilesInFolder(Backup + 'movies_hd', AppDir + 'movies_hd', Found);
  if Copied <> Found then
    Result := False;

  CopyOptionalFile(Backup + 'obi.ini',                   AppDir + 'obi.ini',                   Restored, Result);
  CopyOptionalFile(Backup + 'my_controls.ini',           AppDir + 'my_controls.ini',           Restored, Result);
  CopyOptionalFile(Backup + 'engine_fixes.ini.previous', AppDir + 'engine_fixes.ini.previous', Restored, Result);
  CopyOptionalFile(Backup + 'dxwrapper.ini.previous',    AppDir + 'dxwrapper.ini.previous',    Restored, Result);
end;

{ The same preservation on the install-over path, where nothing is copied out. Runs before the first
  file is written and overwrites any older .previous, because the interesting one is the file the
  player was last running.

  Reports failure and the caller stops: the row that installs the new configuration promises this
  file exists. }
function PreserveExistingConfiguration: Boolean;
var
  AppDir: String;
  Preserved: Integer;
begin
  AppDir := AddBackslash(ExpandConstant('{app}'));
  Result := True;
  Preserved := 0;   { counted by the helper, and nothing here has a use for the number }

  CopyOptionalFile(AppDir + 'engine_fixes.ini', AppDir + 'engine_fixes.ini.previous', Preserved, Result);
  CopyOptionalFile(AppDir + 'dxwrapper.ini',    AppDir + 'dxwrapper.ini.previous',    Preserved, Result);
  CopyOptionalFile(AppDir + 'alsoft.ini',       AppDir + 'alsoft.ini.previous',       Preserved, Result);
end;

{ The height the player chose, or -1 for "not now". 0 is a real answer and means the source's own
  resolution, so this cannot report "nothing to do" as zero. }
function ChosenMovieHeight: Integer;
begin
  Result := -1;
  if KeepsFilms or not WizardIsComponentSelected('patch\fmv_player') then
    Exit;

  case MoviePage.SelectedValueIndex of
    0: Result := 0;
    1: Result := 1080;
    2: Result := 1440;
    3: Result := 2160;
  end;
end;

{ How many movies there are to convert, so the bar has a scale. Counted from the game's own folder
  rather than asked of the converter, because the converter only says how many it did once it is
  finished, and by then the bar is over. }
function CountMovies(const Dir: String): Integer;
var
  Rec: TFindRec;
begin
  Result := 0;
  if FindFirst(AddBackslash(Dir) + '*.BIK', Rec) then begin
    try
      repeat
        if (Rec.Attributes and FILE_ATTRIBUTE_DIRECTORY) = 0 then
          Result := Result + 1;
      until not FindNext(Rec);
    finally
      FindClose(Rec);
    end;
  end;
end;

{ Called once per line the converter writes. Its --quiet mode prints one machine-readable line per
  movie, and a progress bar is possible from that without guessing how long anything takes.

  Machine lines go to stdout and anything written for a human to stderr, so Error tells them apart. }
procedure ConvertOnLog(const S: String; const Error, FirstLine: Boolean);
var
  Line: String;
begin
  if Error then
    Exit;

  Line := Trim(S);
  if Line = '' then
    Exit;

  if Copy(Line, 1, 5) = 'DONE ' then begin
    MovieResult := Copy(Line, 6, Length(Line));
    Exit;
  end;

  { Written to the setup log and nowhere else. The converter's own notes go to stderr under
    --quiet and this procedure discards stderr, so without this record the log could say the
    cutscenes were converted and never say which FFmpeg converted them. The installer
    carries its own copy and names it on the command line above; this is the line that
    shows the one it named is the one that ran. }
  if Copy(Line, 1, 7) = 'FFMPEG ' then begin
    Log('convert_movies: ' + Line);
    Exit;
  end;

  if (Copy(Line, 1, 3) = 'OK ') or (Copy(Line, 1, 5) = 'SKIP ') or
     (Copy(Line, 1, 5) = 'FAIL ') then begin
    MovieDone := MovieDone + 1;
    if MovieTotal > 0 then
      ConvertPage.SetProgress(MovieDone, MovieTotal);
    ConvertPage.SetText(ExpandConstant('{cm:ConvertWorking}'), Line);
  end;
end;

{ Runs the converter hidden with a progress page in front of it.

  The script is the one in the patch's unpacked folder, not the copy just installed: the game folder
  is writable by ordinary users on purpose, and this runs with Setup's rights. }
{ One field out of the converter's summary line, which is "converted=n skipped=n failed=n".
  Returns -1 when the field is not there, so a summary in some future shape reads as unknown rather
  than as zero. }
function SummaryCount(const Summary, Field: String): Integer;
var
  P: Integer;
  Digits: String;
begin
  Result := -1;
  P := Pos(Field + '=', Summary);
  if P = 0 then
    Exit;

  P := P + Length(Field) + 1;
  Digits := '';
  while (P <= Length(Summary)) and (Summary[P] >= '0') and (Summary[P] <= '9') do begin
    Digits := Digits + Summary[P];
    P := P + 1;
  end;

  if Digits <> '' then
    Result := StrToIntDef(Digits, -1);
end;

{ The size chosen on the starting resolution page, or 0x0 for "leave the setting alone". Reported
  as a pair because a screen is two numbers and this makes no assumption about their ratio: an
  ultrawide and a 4:3 panel both arrive here as themselves. }
procedure ChosenStartSize(var W, H: Integer);
begin
  W := 0;
  H := 0;
  if KeepsSettings or not WizardIsComponentSelected('patch\enhanced_resolution') then
    Exit;

  case StartSizePage.SelectedValueIndex of
    0: begin W := ScreenWidth; H := ScreenHeight; end;
    1: begin W := 1920; H := 1080; end;
    2: begin W := 2560; H := 1440; end;
    3: begin W := 3840; H := 2160; end;
    4: ParseSize(StartSizeEdit.Text, W, H);
  end;

  { 640x480 is the smallest mode the engine builds a list for, so anything under it is not a
    resolution the game can open and is left to the game's own default rather than written. }
  if (W < 640) or (H < 480) then begin
    W := 0;
    H := 0;
  end;
end;


procedure ConvertMovies;
var
  Height, ResultCode: Integer;
  Converted, Skipped: Integer;
  Script, Params: String;
  InstalledFFmpeg, FFmpegExe: String;
begin
  Height := ChosenMovieHeight;
  if Height < 0 then
    Exit;

  Script := ExpandConstant('{#PatchTmp}\tools\openphantom_convert.exe');
  if not FileExists(Script) then begin
    MsgBox(UserMessage('ConvertNoScript', Script), mbError, MB_OK);
    Exit;
  end;

  MovieTotal := CountMovies(ExpandConstant('{app}\GAMEDATA\MOVIE'));
  MovieDone := 0;
  MovieResult := '';

  { The converter is told which FFmpeg to use on the command line below, so this is not what makes
    the conversion work. It is here for what FFmpeg itself may go looking for, and because the
    scripts installed alongside do search PATH; putting the copy under mods\fmv on it costs nothing
    and removes a difference between the two ways of running a conversion. This changes the
    environment of this process only, which the converter inherits; nothing is written to the
    machine's environment. }
  SetEnvironmentVariable('PATH',
    ExpandConstant('{app}\mods\fmv') + ';' + GetEnv('PATH'));

  { --ffmpeg names the copy this installer carried, rather than leaving the converter to find one.
    The converter never downloads and never consults a cache, so both of the seams the old
    PowerShell step had to be argued shut are simply absent here; naming the file is still worth
    doing, because an elevated process should run the binary it just verified rather than whichever
    one a search settles on. The player-started "Convert Movies.bat" passes nothing and is neither
    elevated nor silent. }
  // Run it from {tmp}, not from where it was just installed. [Dirs] grants users-modify on {app},
  // because the game keeps its settings and saves inside its own folder and cannot run otherwise,
  // and Windows passes that grant down by inheritance to everything created underneath it, which
  // includes mods\fmv\ffmpeg.exe. This step runs inside an elevated process, so running a file
  // out of a directory every user of the machine can write to is the wrong way round.
  //
  // Setup rewrites ffmpeg.exe on every installation, so the file copied here is its own rather than
  // whatever happened to be there. What that does not cover is the gap between the file copy stage
  // and this step, which is seconds rather than instants. {tmp} belongs to Setup, and copying into
  // it closes that gap.
  //
  // A failed copy falls back to the installed path, with the reason in the log, rather than
  // abandoning the conversion. That fallback is exactly what this did before the staging existed,
  // so it cannot be worse than not having tried, and it is recorded rather than silent.
  //
  // The deeper fix is to stop mods\ inheriting the grant at all, which would also stop anyone
  // swapping a feature DLL under the game between runs. That changes what a player may do with
  // their own installation, so it is not folded in here.
  InstalledFFmpeg := ExpandConstant('{app}\mods\fmv\ffmpeg.exe');
  FFmpegExe := ExpandConstant('{tmp}\ffmpeg.exe');
  if CopyFile(InstalledFFmpeg, FFmpegExe, False) then begin
    Log('convert_movies: staged FFmpeg into ' + FFmpegExe + ', running it from there');
  end else begin
    Log('convert_movies: could not stage FFmpeg into {tmp}, running the installed copy at ' +
        InstalledFFmpeg);
    FFmpegExe := InstalledFFmpeg;
  end;

  Params := 'movies --quiet --game "' + ExpandConstant('{app}') + '"' +
            ' --ffmpeg "' + FFmpegExe + '"' +
            ' --height ' + IntToStr(Height);

  ConvertPage.SetText(ExpandConstant('{cm:ConvertPreparing}'), '');
  ConvertPage.SetProgress(0, MovieTotal);
  ConvertPage.Show;
  try
    if not ExecAndLogOutput(Script, Params, ExpandConstant('{app}'), SW_HIDE,
                            ewWaitUntilTerminated, ResultCode, @ConvertOnLog) then
      ResultCode := -1;
  finally
    ConvertPage.Hide;
  end;

  { The summary line is what the message reports, because "it stopped" and "it converted eleven of
    them" are different things to be told. An exit code with no summary means it never got as far as
    converting anything, which is its own answer. }
  if (ResultCode = 0) and (MovieResult <> '') then begin
    { A successful run can still have encoded nothing, in two different ways, and the difference is
      everything the player needs to know. The converter reports success for all of them, so
      testing the exit code alone said "the cutscenes were converted" whether it did eleven films
      or none.

      Either count reads as -1 when the summary line is not in the shape expected. That is not
      evidence of nothing having happened, so it falls to the general message rather than to a
      claim about films that were or were not found. }
    Converted := SummaryCount(MovieResult, 'converted');
    Skipped   := SummaryCount(MovieResult, 'skipped');

    if (Converted = 0) and (Skipped > 0) then
      { Every film already had an mp4 beside it, so the size just chosen was applied to none. }
      MsgBox(UserMessage('ConvertKept', MovieResult), mbInformation, MB_OK)
    else if (Converted = 0) and (Skipped = 0) then
      { Nothing encoded and nothing skipped: there were no .BIK files there to begin with. }
      MsgBox(UserMessage('ConvertNoFilms', MovieResult), mbInformation, MB_OK)
    else
      MsgBox(UserMessage('ConvertDone', MovieResult), mbInformation, MB_OK)
  end
  else if MovieResult <> '' then
    MsgBox(UserMessage('ConvertPartly', MovieResult), mbError, MB_OK)
  else
    MsgBox(UserMessage('ConvertFailed', IntToStr(ResultCode)), mbError, MB_OK);
end;

{ Everything here runs after the last file is written, so nothing a row installs can overwrite it.
  The carry-over goes back first, so movies converted before an earlier installation are in place
  when the converter looks and it skips them instead of producing them again. }
{ Copies the bundled saves into Save\.

  After the carry-over, so this is not a file row: rows are written first and the restore
  would copy the player's own folder straight over them.

  Collisions are overwritten and everything else is left alone. The game numbers its slots with two
  digits, so these eleven occupy 1 to 11.

  The read-only bit is taken off everything in Save\ afterwards. Nothing here sets it, but a folder
  restored from a backup or off a CD can carry it, and a slot the game cannot write back to looks
  like a broken game. }
procedure InstallCompleteSaves;
var
  Rec: TFindRec;
  SaveDir, SrcDir, Target: String;
  Found, Copied, Kept: Integer;
begin
  if not WizardIsComponentSelected('complete_saves') then
    Exit;

  { They are in the folder since the last run, and one that is gone was deleted by the player. }
  if UpdatesOnly and HadCompleteSaves then begin
    Log('complete_saves: this folder has had them, so an update leaves the slots alone');
    Exit;
  end;

  SaveDir := AddBackslash(ExpandConstant('{app}\Save'));
  SrcDir := AddBackslash(ExpandConstant('{#SavesTmp}\Save'));
  Found := 0;
  Copied := 0;
  Kept := 0;

  if not DirExists(SrcDir) then
    Exit;

  { A slot that already holds a save is never written. This used to hand the whole set to
    CopyFilesInFolder, which copies with FailIfExists false because that is what the carry-over
    restore needs, and the restore is putting the player's own files back. Here it meant a returning
    player who reran Setup to update a patch lost slots 1 to 11: complete_saves is part of the
    default install type, UsePreviousSetupType is off so a rerun returns to that default, and the
    error text on this very procedure promises their saved games were not touched. It now is.

    The component is deliberately still offered by default. On a fresh installation nothing
    collides, so all eleven arrive; on a rerun the player keeps every slot they have used and gets
    only the chapters they never started. }
  if FindFirst(SrcDir + '*', Rec) then begin
    try
      repeat
        if (Rec.Attributes and FILE_ATTRIBUTE_DIRECTORY) = 0 then begin
          Found := Found + 1;
          Target := SaveDir + Rec.Name;
          if FileExists(Target) then
            Kept := Kept + 1
          else begin
            if ForceDirectories(RemoveBackslashUnlessRoot(SaveDir)) then begin
              if CopyFile(SrcDir + Rec.Name, Target, True) then begin
                Copied := Copied + 1;
                { Read-only cleared only on what was just written, never on a file the player
                  already had: the media these were compiled from can carry the attribute and the
                  game cannot write a slot that has it. }
                if (Rec.Attributes and FILE_ATTRIBUTE_READONLY) <> 0 then
                  SetFileAttributes(Target, Rec.Attributes and not FILE_ATTRIBUTE_READONLY);
              end;
            end;
          end;
        end;
      until not FindNext(Rec);
    finally
      FindClose(Rec);
    end;
  end;

  Log('complete_saves: ' + IntToStr(Found) + ' carried, ' + IntToStr(Copied) + ' written, ' +
      IntToStr(Kept) + ' slots left alone because the player already had a save there');

  { Only a genuine failure is worth a dialog. A slot kept is the feature working. }
  if (Copied + Kept) <> Found then
    MsgBox(UserMessage('SavesFailed', ExpandConstant('{app}\Save')), mbError, MB_OK);
end;

{ The control settings of the patch that an update keeps, as section/key. The new engine_fixes.ini
  replaces the old one, so without this a player's free look, mouse speed and menu key went back to
  the standard with every update.

  Controls only, and only settings a player makes: the switches of the dev menu's Controls group, the
  keys and pad buttons picked there, and what the pad's two sections offer for tuning by hand. Every
  one of these has had the same standard value in each release since 0.2.1, so an old file cannot
  bring back a standard that was changed for a reason. The picture, the frame rate and the fog do
  change that way between releases and start from the new file. Check a new entry here against the
  older releases before it goes in. The dev menu's saved controls carry the same list, in
  KEPT_SETTINGS of legacy/src/mods/dev_overlay/controls_file.c, and the two change together. }
const
  KeptControlSettings =
    'enhanced_input/MouseLook;enhanced_input/MouseDegreesPerCount;' +
    'enhanced_input/Strafe;enhanced_input/StrafeInvert;enhanced_input/FreeLook;' +
    'enhanced_input/CameraFollow;enhanced_input/AirControl;' +
    'enhanced_input/OriginalMovementKey;enhanced_input/OriginalMovementButton;' +
    'enhanced_input/PadStick;enhanced_input/PadControllerIndex;enhanced_input/PadDeadzone;' +
    'enhanced_input/PadRunThreshold;enhanced_input/PadEngineRightStick;' +
    'enhanced_input/TurnFasterRunning;enhanced_input/RunTurnScale;' +
    'controller_input/Rumble;controller_input/RumbleStrength;' +
    'controller_input/Enabled;controller_input/LookEnabled;controller_input/LookVertical;' +
    'controller_input/PauseEnabled;controller_input/RollEnabled;' +
    'controller_input/ControllerIndex;controller_input/Deadzone;' +
    'controller_input/LookSensitivity;controller_input/TriggerThreshold;' +
    'dev_overlay/OpenKey;dev_overlay/SpawnPlaceKey;dev_overlay/SpawnFaceKey;' +
    'dev_overlay/PadEnabled;dev_overlay/PadOpenButtons;dev_overlay/PadDeadzone;' +
    'dev_overlay/PadPointerSpeed;dev_overlay/PadLookSpeed;' +
    'gameplay/QuickLoadKey;multiplayer/ChatKey;multiplayer/ScoreboardKey;';

{ Writes those settings from the player's last file into the new one, as the text they were. A key the
  old file does not have is left as the new one ships it, and so is one whose value is the same. }
procedure KeepControlSettings;
var
  Old, Ini, Rest, Entry, Section, Key, Value, Failed: String;
  Split, Kept: Integer;
begin
  Ini := ExpandConstant('{app}\engine_fixes.ini');
  Old := ExpandConstant('{app}\engine_fixes.ini.previous');
  if (not FoundPatchSettings) or (not FileExists(Old)) or (not FileExists(Ini)) then
    Exit;

  Failed := '';
  Kept := 0;
  Rest := KeptControlSettings;
  while Rest <> '' do begin
    Split := Pos(';', Rest);
    Entry := Copy(Rest, 1, Split - 1);
    Rest := Copy(Rest, Split + 1, Length(Rest));

    Split := Pos('/', Entry);
    Section := Copy(Entry, 1, Split - 1);
    Key := Copy(Entry, Split + 1, Length(Entry));

    Value := Trim(GetIniString(Section, Key, '', Old));
    if (Value <> '') and (Value <> Trim(GetIniString(Section, Key, '', Ini))) then begin
      if SetIniString(Section, Key, Value, Ini) then begin
        Kept := Kept + 1;
        Log('controls: kept [' + Section + '] ' + Key + '=' + Value);
      end
      else
        AddName('[' + Section + '] ' + Key, Failed);
    end;
  end;
  Log('controls: ' + IntToStr(Kept) + ' setting(s) of the player''s carried into the new '
      + 'engine_fixes.ini');

  if Failed <> '' then
    MsgBox(UserMessage('SettingsFailed', Failed), mbError, MB_OK);
end;

#include "src\kept_settings.iss"

{ The answers that are keys rather than files. After the install, because the row that installs
  engine_fixes.ini replaces it and anything written earlier would go with it.

  A key is written only when the fix that reads it was installed; a section for a DLL that is not in
  mods\ is read by nobody.

  Failure is reported rather than swallowed. It cannot stop the installation, everything is on disk
  by now. }
procedure ApplyChosenSettings;
var
  Ini, Failed: String;
begin
  Ini := ExpandConstant('{app}\engine_fixes.ini');
  if KeepsSettings or not FileExists(Ini) then
    Exit;   { nothing was asked, or the patch was not installed and there is nothing to answer into }

  Failed := '';

  if WizardIsComponentSelected('patch\fmv_player') then
    if not SetIniString('fmv_player', 'Scaling', ChosenMovieScaling, Ini) then
      AddName('[fmv_player] Scaling', Failed);

  if WizardIsComponentSelected('patch\framerate_fix') then
  begin
    if not SetIniString('framerate_fix', 'TargetFps', ChosenTargetFps, Ini) then
      AddName('[framerate_fix] TargetFps', Failed);
    if not SetIniString('framerate_fix', 'MatchDisplayRefresh', ChosenMatchRefresh, Ini) then
      AddName('[framerate_fix] MatchDisplayRefresh', Failed);
    if not SetIniString('framerate_fix', 'RefreshDivisor', ChosenRefreshDivisor, Ini) then
      AddName('[framerate_fix] RefreshDivisor', Failed);
  end;

  if Failed <> '' then
    MsgBox(UserMessage('SettingsFailed', Failed), mbError, MB_OK);
end;

{ The player's own settings file copied beside itself before the steps below write into it. They write
  the sound provider, the resolution picked on its page and, once under Wine, D-pad up. The key and
  pad bindings belong to the player and no step here touches them on Windows. }
procedure BackUpGameSettings;
var
  Backed: Integer;
  Ok: Boolean;
begin
  Backed := 0;
  Ok := True;
  CopyOptionalFile(ExpandConstant('{app}\obi.ini'), ExpandConstant('{app}\obi.ini.previous'),
                   Backed, Ok);
end;

{ Without this line the audio wrapper installs and is never asked for anything. The game reaches EAX
  through a Miles provider plugin, and this key names the plugin word for word; a stock installation
  names the 2D one, which has no 3D and no EAX. The name was read out of MSSEAX.M3D beside the game.

  obi.ini is the player's file, holding their key bindings, resolution and gamma, so one key is
  written and the rest stays as it is.

  Written even when the file does not exist yet. On a fresh installation the game writes it on first
  run, and waiting for that would leave the component inert. }
procedure ApplySoundProvider;
var
  Ini: String;
begin
  if not WizardIsComponentSelected('patch\dsoal') then
    Exit;

  { On an update the wrapper was there already, and another provider is the player's own choice. }
  if UpdatesOnly and HadSoundWrapper then
    Exit;

  Ini := ExpandConstant('{app}\obi.ini');
  if not SetIniString('options', 'Sound 3D Driver',
                      'Microsoft DirectSound3D with Creative Labs EAX(TM)', Ini) then
    MsgBox(UserMessage('SettingsFailed', '[options] Sound 3D Driver' + #13#10), mbError, MB_OK);
end;

{ Gives D-pad up back to players on Wine, once.

  P0JOY is the game's binding for D-pad up. Under Wine the game read the D-pad as held up, so the
  character walked without a hand on the pad, and up to 2.0.1 this installer answered that by writing
  5133 there, the game's own "none". enhanced_input repairs the reading itself now, so 5133 goes back
  to 781, the binding the game ships with: in the bindings in force and in the set the dev menu's
  "PS1 controller layout" keeps aside.

  Once, because after that a 5133 is a choice made on the controls screen. The mark for it is kept
  with Setup's own data beside the uninstall entry. Without enhanced_input there is no repair, so
  nothing is changed and no mark is left.

  Windows never reaches this. }
function GivesDpadUpBack: Boolean;
begin
  Result := RunningUnderWine and WizardIsComponentSelected('patch\enhanced_input');
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  if DpadUpGivenBack or GivesDpadUpBack then
    SetPreviousData(PreviousDataKey, 'DpadUpGivenBack', '1');
end;

procedure GiveDpadUpBackIn(const Section: String);
var
  Ini: String;
begin
  Ini := ExpandConstant('{app}\obi.ini');
  if Trim(GetIniString(Section, 'P0JOY', '', Ini)) <> '5133' then
    Exit;
  if SetIniString(Section, 'P0JOY', '781', Ini) then
    Log('wine: P0JOY (D-pad up) in [' + Section + '] is bound to walking again')
  else
    Log('wine: P0JOY in [' + Section + '] could not be written to ' + Ini + ', so D-pad up stays '
        + 'unbound. The controls screen can bind it by hand.');
end;

procedure GiveDpadUpBack;
begin
  if DpadUpGivenBack or not GivesDpadUpBack then
    Exit;
  GiveDpadUpBackIn('options');
  GiveDpadUpBackIn('openphantom_own_pad_layout');
end;

{ The resolution the game starts at, which is one pair of numbers in its own settings file.
  Nothing is converted and nothing is prepared: the patch reads that resolution and sizes the menus
  from it as the game runs, and follows it again if the player changes it later.

  Silent when the player asked for the setting to be left alone, and silent when the patch is not
  being installed, because then there is nothing here that would read the answer. }
procedure ApplyStartSize;
var
  W, H: Integer;
  Ini, Failed: String;
begin
  ChosenStartSize(W, H);
  if (W = 0) or (H = 0) then
    Exit;

  Ini := ExpandConstant('{app}\obi.ini');
  Failed := '';
  if not SetIniString('options', 'screen_width', IntToStr(W), Ini) then
    Failed := Failed + '[options] screen_width' + #13#10;
  if not SetIniString('options', 'screen_height', IntToStr(H), Ini) then
    Failed := Failed + '[options] screen_height' + #13#10;

  if Failed <> '' then
    MsgBox(UserMessage('SettingsFailed', Failed), mbError, MB_OK);
end;

{ Offers to remove a menu_hd folder an older version of this installer made.

  It is dead weight now and worse than dead. The patch enlarges menu artwork as the game loads it,
  at whatever resolution is in force, so a folder of pictures made for one fixed size holds the
  menus at that size and stops them following a resolution change at all. Between 210 MB and 840 MB
  of it, depending on what it was made for.

  The MANIFEST is the test, not the folder; the whole safety of this step rests on that. Artwork
  somebody drew themselves is still supported and still mounts from a folder of that name, and a
  folder like that must never be offered up for deletion. Only this project's own converter writes
  openphantom_menu_art.txt, and that file's own first lines already say to delete the folder to undo
  it, so the offer is the one the converter itself made.

  Asked rather than done. It is the player's disk and their copy of the game. }
procedure RetireConvertedMenuArt;
var
  Folder: String;
begin
  Folder := ExpandConstant('{app}\menu_hd');
  if not FileExists(Folder + '\openphantom_menu_art.txt') then
    Exit;

  if MsgBox(ExpandConstant('{cm:OldMenuArtFound}'), mbConfirmation, MB_YESNO) <> IDYES then
    Exit;

  if not DelTree(Folder, True, True, True) then
    MsgBox(ExpandConstant('{cm:OldMenuArtFailed}'), mbError, MB_OK);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep <> ssPostInstall then
    Exit;

  if not RestoreCarryOver then
    MsgBox(UserMessage('RestoreFailed', CarryOverDir), mbError, MB_OK);

  if KeepsSettings then
    KeepEverySetting
  else
    KeepControlSettings;
  ApplyChosenSettings;

  BackUpGameSettings;
  ApplySoundProvider;
  ApplyStartSize;
  GiveDpadUpBack;

  InstallCompleteSaves;
  ConvertMovies;
  RetireConvertedMenuArt;
end;

{ Clears one contested name by moving what is there rather than overwriting it.

  BackupIsChainLink is the real difference. The loader forwards everything it does not handle to
  whatever held dinput.dll before and expects it as dinput_orig.dll, so that backup is live and an
  existing one must never be replaced. Nothing forwards to dsound.dll.previous; that wrapper hands
  what it does not answer to the system library, so an older backup can go.

  Returns '' when the slot is clear or was cleared, a message when it cannot be. }
function MakeRoomInSlot(const SlotName, BackupName, MessageName: String;
                        const BackupIsChainLink: Boolean): String;
var
  AppDir, Existing, Backup: String;
begin
  Result := '';
  AppDir := ExpandConstant('{app}');
  Existing := AddBackslash(AppDir) + SlotName;
  Backup   := AddBackslash(AppDir) + BackupName;

  if not FileExists(Existing) then
    Exit;
  if SlotHoldsOurFile(AppDir, SlotName) then
    Exit;   { a previous run of this installer, or the same library by hand; ours to replace }

  if FileExists(Backup) then begin
    if BackupIsChainLink then begin
      Result := UserMessage(MessageName, Existing);
      Exit;
    end;
    DeleteFile(Backup);
  end;

  if not RenameFile(Existing, Backup) then
    Result := UserMessage(MessageName, Existing);
end;

{ Moves aside a controller wrapper left by an older release of this installer, which installed it as
  winmm.dll.

  Leaving it is not harmless. On a machine where that name is not redirected the game loads it, so
  the older wrapper would quietly take precedence over the one being installed now, and nothing
  would say so. It is moved rather than deleted, under the same .previous name every other
  configuration keeps.

  Only when it is ours. A winmm.dll carrying somebody else's code is left exactly where it is: this
  installer no longer writes that name and therefore no longer contests it.

  Reported and not fatal. The new installation is complete and correct without this, and the one
  machine it matters on is the one that did not need the bridge in the first place. }
procedure RetireOldControllerWrapper;
var
  Existing, Backup: String;
begin
  Existing := ExpandConstant('{app}\winmm.dll');
  if not FileExists(Existing) then
    Exit;
  if not FileContainsMarker(Existing, 'Xidi') then
    Exit;

  Backup := ExpandConstant('{app}\winmm.dll.previous');
  if FileExists(Backup) then
    DeleteFile(Backup);

  if not RenameFile(Existing, Backup) then
    MsgBox(UserMessage('OldWrapperFailed', Existing), mbError, MB_OK);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ArchivePath, OutputPath, LogPath, ExtractorPath: String;
  Detail: AnsiString;   { LoadStringFromFile reads bytes, and the extractor writes plain ASCII }
  ResultCode: Integer;
begin
  Result := '';
  NeedsRestart := False;

  { For a run that never showed the resolution page. The settings are still in the folder here. }
  PreselectStartSize;

  if FileExists(ExpandConstant('{app}\engine_fixes.ini')) then
    FoundPatchSettings := True;

  DpadUpGivenBack := GetPreviousData('DpadUpGivenBack', '') = '1';
  HadSoundWrapper := SlotHoldsOurFile(ExpandConstant('{app}'), 'dsound.dll');
  HadCompleteSaves := ListHas(LastRunValue('Selected Components'), 'complete_saves');

  RunIsUpdate := UpdatesOnly;
  RunIsSettled := True;
  if RunIsUpdate then
    Log('this run updates the patches in ' + ExpandConstant('{app}') + ' and does not read the disc');

  { First, because a clean reinstall removes the folder the steps below would inspect. The rescue is
    checked before the delete, which is the only point where checking it is still worth anything. }
  if WantsCleanReinstall then begin
    if not BackUpExistingInstall(RescuedFileCount) then begin
      Result := UserMessage('CarryOverFailed', CarryOverDir);
      Exit;
    end;
    if not RemoveExistingInstall then begin
      Result := UserMessage('RemoveFailed', ExpandConstant('{app}'));
      Exit;
    end;
  end
  else if not PreserveExistingConfiguration then begin
    { The other path's half of the same promise. The clean path carried both configurations out a
      moment ago; here they are copied beside themselves instead, because nothing is being deleted
      and there is nowhere they need to travel to. }
    Result := UserMessage('PreserveFailed', ExpandConstant('{app}'));
    Exit;
  end;

  if WizardIsComponentSelected('patch') then begin
    Result := MakeRoomInSlot('dinput.dll', 'dinput_orig.dll', 'DinputTaken', True);
    if Result <> '' then
      Exit;
  end;

  { This installer no longer installs a controller wrapper at all, so there is no slot of its own
    needing room. What a much older release left under the name winmm.dll still has to go, the same
    as it always did: the name is not ours and never answers to a controller any more. }
  RetireOldControllerWrapper;

  if WizardIsComponentSelected('patch\dsoal') then begin
    Result := MakeRoomInSlot('dsound.dll', 'dsound.dll.previous', 'DsoundTaken', False);
    if Result <> '' then
      Exit;
  end;

  if RunIsUpdate then
    Exit;   { big.lab is there }

  ArchivePath   := AddBackslash(DiscPage.Values[0]) + 'GAMEDATA\GOBS\BIG.Z';
  OutputPath    := ExpandConstant('{tmp}\big.lab');
  LogPath       := ExpandConstant('{tmp}\is3_extract.log');
  ExtractorPath := ExpandConstant('{tmp}\is3_extract.exe');

  ExtractTemporaryFile('is3_extract.exe');
  WizardForm.PreparingLabel.Caption := ExpandConstant('{cm:Expanding}');

  if not Exec(ExtractorPath,
              '"' + ArchivePath + '" big.lab "' + OutputPath + '" --log "' + LogPath + '"',
              '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
    ResultCode := -1;

  if ResultCode <> 0 then begin
    { The log holds the extractor's own account of which step failed. It lives in the temporary
      folder, which is deleted on the way out, so it is read into the message while it still
      exists rather than pointed at. }
    Detail := '';
    LoadStringFromFile(LogPath, Detail);
    { The argument list must not begin a line: Inno reads a leading '[' as a section tag, even
      inside [Code]. }
    Result := FmtMessage(ExpandConstant('{cm:ExpandFailed}'), [IntToStr(ResultCode),
                         String(Detail)]);
  end;
end;
