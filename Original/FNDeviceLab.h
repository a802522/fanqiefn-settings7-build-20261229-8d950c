#pragma once
// Opt-in build for a UIKit application that links this library for testing.
// Public UIKit only. No private class names or method replacement.
#if FN_DEVICE_LAB
static char fnLabButtonKey,fnLaunchHandledKey;
static NSTimeInterval fnLaunchDeadline;
// Never change selection on a settings edit, re-opening the menu or resuming.
static void fnTryInitialChoice(UIWindow *window){
    if(objc_getAssociatedObject(window,&fnLaunchHandledKey) || NSProcessInfo.processInfo.systemUptime>fnLaunchDeadline)return;
    if(!FNReadNavigationSettings().start){
        objc_setAssociatedObject(window,&fnLaunchHandledKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);return;
    }
    for(UITabBarController *tabs in fnBoundBottomHosts().allObjects){
        if(tabs.viewIfLoaded.window!=window)continue;
        objc_setAssociatedObject(window,&fnLaunchHandledKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        FNApplyLaunchChoice(tabs);return;
    }
}
static void fnCollectTabs(UIViewController *vc,UIWindow *window,NSMutableArray *found,int depth){
    if(!vc || depth>16 || vc.viewIfLoaded.window!=window || vc.view.hidden || vc.view.alpha<0.01)return;
    if([vc isKindOfClass:UITabBarController.class]){[found addObject:vc];return;}
    if([vc isKindOfClass:UINavigationController.class]){
        fnCollectTabs(((UINavigationController *)vc).topViewController,window,found,depth+1);return;
    }
    for(UIViewController *child in vc.childViewControllers)fnCollectTabs(child,window,found,depth+1);
}
static NSString *fnLabBind(UIWindow *window){
    NSMutableArray *found=[NSMutableArray array];
    fnCollectTabs(window.rootViewController,window,found,0);
    if(!found.count)return fnMatchLooseBar(window,@"D4 · A 未找到标准底栏");
    if(found.count!=1)return @"D4 · B 多个底栏，未修改";
    UITabBarController *tabs=found.firstObject;
    UITabBar *bar=tabs.tabBar;
    if(bar.hidden || bar.alpha<0.01 || bar.window!=window || CGRectIsEmpty(bar.bounds) ||
       !CGRectIntersectsRect([bar convertRect:bar.bounds toView:window],window.bounds))return fnMatchLooseBar(window,@"D4 · C 标准底栏不可见");
    fnReleaseLooseBar(bar);
    NSMutableDictionary *existing=objc_getAssociatedObject(tabs,&bottomBindingKey);
    if(existing && fnSameTabList(tabs.viewControllers,existing[@"last"])){
        fnSyncBadges(existing,fnHideBadges(fnCurrent()));
        return @"D4 · 标准底栏已连接";
    }
    if(existing)FNUnbindBottomTabs(tabs);
    NSArray *labels=fnBottomLabels();
    if(tabs.viewControllers.count!=labels.count || bar.items.count!=labels.count)
        return [NSString stringWithFormat:@"D4 · D 页面%lu / 标签%lu",(unsigned long)tabs.viewControllers.count,(unsigned long)bar.items.count];
    NSMutableArray *slots=[NSMutableArray array];
    for(UIViewController *page in tabs.viewControllers){
        UITabBarItem *item=page.tabBarItem;
        if(item!=bar.items[slots.count])return @"D4 · E 标签与页面不对应";
        NSMutableArray *candidates=[NSMutableArray arrayWithObjects:item.title?:@"",item.accessibilityLabel?:@"",page.title?:@"",nil];
        if([page isKindOfClass:UINavigationController.class]){
            UIViewController *first=((UINavigationController *)page).viewControllers.firstObject;
            if(first.title)[candidates addObject:first.title];
        }
        NSUInteger slot=NSNotFound;
        for(NSString *candidate in candidates){
            NSString *title=[candidate stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
            NSUInteger match=[labels indexOfObject:title];
            if(match==NSNotFound)continue;
            if(slot!=NSNotFound && slot!=match)return @"D4 · F 标题冲突";
            slot=match;
        }
        if(slot==NSNotFound || [slots containsObject:@(slot)])return [NSString stringWithFormat:@"D4 · G 第%lu项标题缺失或重复",(unsigned long)slots.count+1];
        [slots addObject:@(slot)];
    }
    return FNBindBottomTabs(tabs,slots)?@"D4 · 标准底栏已连接":@"D4 · H 绑定失败";
}
static void fnLabPresent(UIWindow *window){
    UIViewController *root=window.rootViewController;
    if(!root || root.presentedViewController || root.isBeingDismissed || !root.viewIfLoaded.window)return;
    objc_setAssociatedObject(window,&fnLaunchHandledKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    NSString *status=fnLabBind(window);
    BOOL full=[status isEqual:@"D4 · 标准底栏已连接"];
    BOOL standalone=[status hasPrefix:@"D4 · S "];
    id owner=full || standalone?fnCaptureBarOwner(window,standalone):nil;
    UIViewController *settings=fnMakeSettingsForOwner(owner,full);
    settings.navigationItem.prompt=status;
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
    if(!window.rootViewController.presentedViewController){
        FNNavigationSettings nav=FNReadNavigationSettings();
        if(FNReadSettings().enabled || nav.bottomHidden || nav.start || fnHideBadges(fnCurrent())){
            if([fnLabBind(window) isEqual:@"D4 · 标准底栏已连接"])fnTryInitialChoice(window);
        }else fnTryInitialChoice(window);
    }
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
        fnLaunchDeadline=NSProcessInfo.processInfo.systemUptime+6;
        NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
        [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note){fnLaunchDeadline=0;}];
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
