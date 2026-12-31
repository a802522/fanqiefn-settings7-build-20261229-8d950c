#pragma once
#import <UIKit/UIKit.h>
#import "ConfigRules.h"
#import "NavigationChoices.h"
#pragma GCC visibility push(default)
// Main thread only. The host owns placement of the entry in its settings list.
UIViewController *FNMakeSettings(void);
UIButton *FNSettingsEntry(UIViewController *host);
FNValues FNReadSettings(void);
// Saved display mode, also available to previews while glass is disabled.
FNGlassMode FNReadGlassMode(void);
// Host-facing values. With the master switch off, all tabs are visible and
// the app chooses the launch page. Stored choices remain intact.
FNNavigationSettings FNReadNavigationSettings(void);
extern NSString *const FNNavigationSettingsDidChange;

// Main thread only. One slot per current viewController, in the same order.
// Slots 0…4 refer to the settings order; -1 leaves an item's visibility and images unmanaged.
// While glass is enabled, named slots follow the saved text/icon display mode.
// Turning glass off or unbinding restores the titles and images still owned by this binding.
// Unbind before the host rebuilds its tab list, then bind again with a fresh map.
BOOL FNBindBottomTabs(UITabBarController *host,NSArray<NSNumber *> *slots);
void FNUnbindBottomTabs(UITabBarController *host);
// Non-owning bindings for host-supplied controls on the main thread.
// Hidden keys must be known hide.* entries; top slots are 0…4 in settings order.
// Binding owns view.hidden until unbound and preserves the initial hidden value.
// Unbind before the host changes that value or reuses the control.
BOOL FNBindHiddenItem(UIView *view,NSString *key);
BOOL FNBindTopItem(UIView *view,NSInteger slot);
void FNUnbindItem(UIView *view);
// Call once per cold launch after binding tabs, not on preference edits/resume.
// Returns NO for follow-app, absent targets, or a changed/unbound tab list.
BOOL FNApplyLaunchChoice(UITabBarController *host);

// Explicit host adapter. Invalid tab maps still leave settings accessible.
typedef NS_ENUM(NSInteger,FNEntryStatus){
    FNEntryInvalid=0, FNEntrySettingsOnly=1, FNEntryConnected=2
};
FNEntryStatus FNConnectSettings(UIStackView *list,UIViewController *presenter,
                                UITabBarController *tabs,NSArray<NSNumber *> *slots);
void FNRemoveSettingsRow(UIStackView *list);
// One host-owned behavior per key; keep the returned token alive while in use.
// The handler receives effective changes on the main thread. Do not capture the token.
id FNRegisterPreference(NSString *key,void (^apply)(BOOL enabled));
void FNRemovePreference(id token);
#pragma GCC visibility pop
