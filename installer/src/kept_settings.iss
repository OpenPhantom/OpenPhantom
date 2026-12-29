{ The player's settings over an update. Included from the middle of the main script's code, after
  KeepControlSettings, which is what the two ways of installing from the disc use instead.

  An update promises to leave the settings alone, and the new files replace the old ones, so every
  value the player had is written into the new file. The new file and not the old one, because it has
  the new keys and the comments that explain them. }

const
  { Values that shipped as the standard before patch 1.0.0 and were changed since for a reason. In a
    file from before 1.0.0 such a value is the old standard and not a choice, so the new standard
    stays. Found by comparing the file of every release with this one's; 1.0.0 and later changed
    none. }
  RetiredStandards =
    ';variable_fov/menuslider=1;view_distance_fix/foginsidecut=1;' +
    'view_distance_fix/twosidedsevered=1;view_distance_fix/fogbandscale=0.60;' +
    'dismemberment/mode=2;dev_overlay/devmenusize=1.0;d3d9/enablevsync=0;';

  { Keys that no release reads any more. }
  RetiredKeys =
    ';enhanced_input/freelookaimkeepsmovement;enhanced_input/freelookaimsnap;' +
    'enhanced_input/mousesmoothingms;view_distance_fix/vertexfog;d3d9/forcemipmapautogen;';

{ True when the player's file is from before patch 1.0.0. Every file since has this key and none
  before it did. }
function SettingsAreOld(const Old: String): Boolean;
begin
  Result := GetIniString('decal_fix', 'DryAtStart', '', Old) = '';
end;

{ Writes every value of Old that differs into Fresh. A key that Fresh does not have is written as well:
  the game adds some of its own while it runs, the remembered servers among them. }
procedure CarrySettings(const Old, Fresh: String; const DropRetired: Boolean; var Failed: String);
var
  Lines: TArrayOfString;
  I, Split, Kept: Integer;
  Line, Section, Key, Name, Value: String;
begin
  if (not FileExists(Old)) or (not FileExists(Fresh)) or (not LoadStringsFromFile(Old, Lines)) then
    Exit;

  Section := '';
  Kept := 0;
  for I := 0 to GetArrayLength(Lines) - 1 do begin
    Line := Trim(Lines[I]);
    Split := Pos('=', Line);
    if (Line = '') or (Line[1] = ';') or (Line[1] = '#') then
      Continue;
    if Line[1] = '[' then begin
      Split := Pos(']', Line);
      if Split > 2 then
        Section := Copy(Line, 2, Split - 2)
      else
        Section := '';
      Continue;
    end;
    if (Section = '') or (Split < 2) then
      Continue;

    { Read back by name rather than taken from the line: a key that stands twice counts once, with
      the value the game reads. }
    Key := Trim(Copy(Line, 1, Split - 1));
    Value := Trim(GetIniString(Section, Key, '', Old));
    Name := Lowercase(Section + '/' + Key);

    if Pos(';' + Name + ';', RetiredKeys) > 0 then
      Continue;
    if DropRetired and (Pos(';' + Name + '=' + Lowercase(Value) + ';', RetiredStandards) > 0) then begin
      Log('update: [' + Section + '] ' + Key + '=' + Value + ' was an old standard, not kept');
      Continue;
    end;
    if (Value = Trim(GetIniString(Section, Key, '', Fresh))) and
       IniKeyExists(Section, Key, Fresh) then
      Continue;

    if SetIniString(Section, Key, Value, Fresh) then begin
      Kept := Kept + 1;
      Log('update: kept [' + Section + '] ' + Key);
    end
    else
      AddName('[' + Section + '] ' + Key, Failed);
  end;
  Log('update: ' + IntToStr(Kept) + ' setting(s) of the player''s carried into ' + Fresh);
end;

procedure KeepEverySetting;
var
  AppDir, Failed: String;
  Old: Boolean;
begin
  AppDir := AddBackslash(ExpandConstant('{app}'));
  Failed := '';
  Old := SettingsAreOld(AppDir + 'engine_fixes.ini.previous');

  CarrySettings(AppDir + 'engine_fixes.ini.previous', AppDir + 'engine_fixes.ini', Old, Failed);

  { Only from a file our own wrapper was running with, which the slot was cleared for otherwise. }
  CarrySettings(AppDir + 'dxwrapper.ini.previous', AppDir + 'dxwrapper.ini', Old, Failed);

  { Never changed by a release, so the player's own goes back whole. }
  if HadSoundWrapper and FileExists(AppDir + 'alsoft.ini.previous') then
    if not CopyFile(AppDir + 'alsoft.ini.previous', AppDir + 'alsoft.ini', False) then
      AddName('alsoft.ini', Failed);

  if Failed <> '' then
    MsgBox(UserMessage('SettingsFailed', Failed), mbError, MB_OK);
end;
