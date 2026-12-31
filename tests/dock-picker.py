from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Original'
ui=(root/'SettingsUI.h').read_text()
menu=(root/'FNDockModeMenu.h').read_text()
main=ui.split('static UIViewController *fnMakeSettingsForOwner(',1)[1]
params=ui.split('static UIViewController *fnParameters(',1)[1].split('static char startSummaryKey',1)[0]
assert 'fnLink(glass,@"液态玻璃参数调节",nil' in main
assert 'FNMakeDockModeMenu' not in main and 'Dock 栏显示方式' not in main
assert 'UISegmentedControl' not in ui+menu and 'selectedSegmentIndex' not in ui+menu
assert params.index('fnPreview(stack)')<params.index('addArrangedSubview:dockMenu')<params.index('fnSlider(stack')
assert 'showsMenuAsPrimaryAction=YES' in menu and 'button.menu=[UIMenu' in menu
assert '@[@(FNGlassIconOnly),@(FNGlassTextOnly),@(FNGlassTextAndIcon)]' in menu
for key,name in [('FNGlassIconOnly','图标'),('FNGlassTextOnly','文字'),('FNGlassTextAndIcon','图文')]:
    assert f'case {key}:return @"{name}";' in menu
assert 'item.state=mode==selected?UIMenuElementStateOn:UIMenuElementStateOff' in menu
assert 'fnUpdateDockMenu(row,weakValue,mode,changed)' in menu and 'changed(mode)' in menu
assert 'draftMode=mode;' in params and 'FNPreviewSetMode(view,mode)' in params
assert 'FNGlassModeKey:@(draftMode)' in params and 'fnGlassDraftPatch(initial,current,draft)' in params
assert not any(x in menu+params.split('UIBarButtonSystemItemDone')[0] for x in ('fnCommit(', 'fnApplyConfig(', 'NSUserDefaults'))
store=(root/'ConfigStore.h').read_text()
assert 'fnMigrateDockSwitch(raw)' in store and 'fnMigrateDockSwitch(values)' in store
assert '[flag boolValue]?FNGlassTextAndIcon:FNGlassTextOnly' in store
print('Dock parameter menu, checkmark, draft, save and migration wiring OK')
