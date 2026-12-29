import unreal as u
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
u.SystemLibrary.execute_console_command(world,'Wira.BakeCombatTakes')
u.SystemLibrary.quit_editor()
