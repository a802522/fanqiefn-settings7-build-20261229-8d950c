#pragma once
// Opt-in build for a UIKit application that links this library for testing.
// Public UIKit only. No private class names or method replacement.
#if FN_DEVICE_LAB
static char fnLabButtonKey;
static UITabBarController *fnStandardTabs(UIViewController *vc){
    for(int depth=0;vc && depth<12;depth++){
        if([vc isKindOfClass:UITabBarController.class])return (UITabBarController *)vc;
        if([vc isKindOfClass:UINavigationController.class])vc=((UINavigationController *)vc).visibleViewController;
        else if([vc isKindOfClass:UISplitViewController.class])vc=((UISplitViewController *)vc).viewControllers.lastObject;
        else break;
    }
    return nil;
}
static BOOL fnLabBind(UIWindow *window){
    UITabBarController *tabs=fnStandardTabs(window.rootViewController);
    if(!tabs || !tabs.isViewLoaded || tabs.view.window!=window)return NO;
    NSDictionary *existing=objc_getAssociatedObject(tabs,&bottomBindingKey);
    if(existing && fnSameTabList(tabs.viewControllers,existing[@"last"]))return YES;
    if(existing)FNUnbindBottomTabs(tabs);
    NSArray *labels=fnBottomLabels();
    if(tabs.viewControllers.count!=labels.count || tabs.tabBar.hidden || tabs.tabBar.window!=window)return NO;
    NSMutableArray *slots=[NSMutableArray array];
    for(UIViewController *page in tabs.viewControllers){
        NSString *title=page.tabBarItem.title;
        if(!title.length)return NO;
        NSUInteger slot=[labels indexOfObject:title];
        if(slot==NSNotFound || [slots containsObject:@(slot)])return NO;
        [slots addObject:@(slot)];
    }
    return FNBindBottomTabs(tabs,slots);
}
static void fnLabPresent(UIWindow *window){
    UIViewController *root=window.rootViewController;
    if(!root || root.presentedViewController || root.isBeingDismissed || !root.viewIfLoaded.window)return;
    BOOL ready=fnLabBind(window);
    UIViewController *settings=FNMakeSettings();
    settings.navigationItem.prompt=ready?@"D1 · 标准底栏已连接":@"D1 · 底栏未连接，仅预览";
    __weak UIViewController *weakSettings=settings;
    UIButton *entry=objc_getAssociatedObject(window,&fnLabButtonKey);
    __weak UIWindow *weakWindow=window;
    settings.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone primaryAction:[UIAction actionWithHandler:^(UIAction *action){
        [weakSettings dismissViewControllerAnimated:YES completion:^{entry.hidden=NO;[weakWindow bringSubviewToFront:entry];}];
    }]];
    UINavigationController *nav=[[UINavigationController alloc] initWithRootViewController:settings];
    nav.modalPresentationStyle=UIModalPresentationFullScreen;
    [root presentViewController:nav animated:YES completion:nil];
    if(root.presentedViewController==nav)entry.hidden=YES;
}
static void fnLabAttach(UIWindow *window){
    if(!window.isKeyWindow || window.hidden || window.windowLevel!=UIWindowLevelNormal || !window.rootViewController)return;
    UIButton *button=objc_getAssociatedObject(window,&fnLabButtonKey);
    if(!button){
        __weak UIWindow *weakWindow=window;
        UIButtonConfiguration *c=[UIButtonConfiguration tintedButtonConfiguration];
        c.title=@"番茄净化";c.cornerStyle=UIButtonConfigurationCornerStyleCapsule;
        c.baseForegroundColor=UIColor.systemOrangeColor;c.baseBackgroundColor=UIColor.secondarySystemBackgroundColor;
        button=[UIButton buttonWithConfiguration:c primaryAction:nil];
        button.accessibilityIdentifier=@"fn.device.entry";
        [button addAction:[UIAction actionWithHandler:^(UIAction *action){fnLabPresent(weakWindow);}] forControlEvents:UIControlEventTouchUpInside];
        button.translatesAutoresizingMaskIntoConstraints=NO;
        objc_setAssociatedObject(window,&fnLabButtonKey,button,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(!button.superview){
        [window addSubview:button];
        [NSLayoutConstraint activateConstraints:@[
            [button.trailingAnchor constraintEqualToAnchor:window.safeAreaLayoutGuide.trailingAnchor constant:-8],
            [button.centerYAnchor constraintEqualToAnchor:window.safeAreaLayoutGuide.centerYAnchor constant:74],
            [button.heightAnchor constraintGreaterThanOrEqualToConstant:44]]];
    }
    if(!window.rootViewController.presentedViewController)[window bringSubviewToFront:button];
    if(FNReadSettings().enabled)fnLabBind(window);
}
static void fnLabRefresh(void){
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes){
        if(![scene isKindOfClass:UIWindowScene.class] || scene.activationState!=UISceneActivationStateForegroundActive)continue;
        for(UIWindow *window in ((UIWindowScene *)scene).windows)fnLabAttach(window);
    }
    // Applications using the pre-scene UIApplicationDelegate lifecycle.
    if(!UIApplication.sharedApplication.connectedScenes.count){
        id<UIApplicationDelegate> delegate=UIApplication.sharedApplication.delegate;
        if([delegate respondsToSelector:@selector(window)])fnLabAttach(delegate.window);
    }
}
__attribute__((constructor)) static void fnLabStart(void){
    dispatch_async(dispatch_get_main_queue(),^{
        if([NSBundle.mainBundle.bundlePath.pathExtension isEqual:@"appex"])return;
        NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
        for(NSString *name in @[UIApplicationDidBecomeActiveNotification,UISceneDidActivateNotification,UIWindowDidBecomeKeyNotification]){
            [center addObserverForName:name object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note){
                dispatch_async(dispatch_get_main_queue(),^{fnLabRefresh();});
            }];
        }
        fnLabRefresh();
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{fnLabRefresh();});
    });
}
#endif
