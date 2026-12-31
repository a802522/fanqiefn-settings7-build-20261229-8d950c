#pragma once
// Standalone UITabBar: appearance only. Never change selection, items or delegate.
static char fnLooseKey;
static NSHashTable<UITabBar *> *fnLooseBars(void){
    static NSHashTable *bars;static dispatch_once_t once;
    dispatch_once(&once,^{bars=[NSHashTable weakObjectsHashTable];});
    return bars;
}
static void fnReleaseLooseBar(UITabBar *bar){
    NSMutableDictionary *state=objc_getAssociatedObject(bar,&fnLooseKey);
    if(!state)return;
    fnSyncBadges(state,NO);fnRestoreGlassImages(state);fnStyleTabs(bar,state,NO);
    [fnLooseBars() removeObject:bar];
    objc_setAssociatedObject(bar,&fnLooseKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static BOOL fnUpdateLooseBar(UITabBar *bar,BOOL enabled,FNGlassMode mode){
    NSMutableDictionary *state=objc_getAssociatedObject(bar,&fnLooseKey);
    if(!state)return NO;
    if(!fnSameTabList(bar.items,state[@"standaloneItems"])){
        fnReleaseLooseBar(bar);return NO;
    }
    fnSyncBadges(state,fnHideBadges(fnCurrent()));
    fnApplyGlassImages(state,enabled,mode);
    fnStyleTabs(bar,state,enabled);return YES;
}
#if FN_DEVICE_LAB
static void fnVisibleBars(UIView *root,UIWindow *window,NSMutableArray *bars,NSUInteger depth){
    if(!root || root.window!=window || root.hidden || root.alpha<0.01 || depth>32 || bars.count>1)return;
    if([root isKindOfClass:UITabBar.class]){
        CGRect frame=[root convertRect:root.bounds toView:window];
        if(CGRectIntersectsRect(window.bounds,frame) && CGRectGetMidY(frame)>CGRectGetMidY(window.bounds))
            [bars addObject:root];
        return;
    }
    for(UIView *child in root.subviews)fnVisibleBars(child,window,bars,depth+1);
}
static NSString *fnMatchLooseBar(UIWindow *window,NSString *missing){
    NSMutableArray *bars=[NSMutableArray array];
    fnVisibleBars(window.rootViewController.viewIfLoaded,window,bars,0);
    if(!bars.count)return missing;
    if(bars.count!=1)return @"D4 · B 多个底栏，未修改";
    UITabBar *bar=bars.firstObject;
    if([bar.delegate isKindOfClass:UITabBarController.class])return missing;
    NSDictionary *old=objc_getAssociatedObject(bar,&fnLooseKey);
    if(old && !fnSameTabList(bar.items,old[@"standaloneItems"])){fnReleaseLooseBar(bar);old=nil;}
    if(old)fnSyncBadges(old,fnHideBadges(fnCurrent()));
    if(!old){
        NSArray *names=fnBottomLabels();
        if(bar.items.count!=names.count)return @"D4 · I 独立标签数不匹配";
        NSMutableArray *slots=[NSMutableArray array];
        for(UITabBarItem *item in bar.items){
            NSUInteger slot=NSNotFound;
            for(NSString *label in @[item.title?:@"",item.accessibilityLabel?:@""]){
                NSUInteger index=[names indexOfObject:[label stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]];
                if(index==NSNotFound)continue;
                if(slot!=NSNotFound && slot!=index)return @"D4 · J 独立标签冲突";
                slot=index;
            }
            if(slot==NSNotFound || [slots containsObject:@(slot)])return @"D4 · J 独立标签无法匹配";
            [slots addObject:@(slot)];
        }
        NSMutableDictionary *state=[@{@"standaloneItems":[bar.items copy],@"slots":[slots copy]} mutableCopy];
        objc_setAssociatedObject(bar,&fnLooseKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [fnLooseBars() addObject:bar];
        fnUpdateLooseBar(bar,FNReadSettings().enabled,FNReadGlassMode());
    }
    return @"D4 · S 独立底栏，仅样式";
}
// Read actual item fields, not the switch values. Do not log application content.
static id fnCaptureBarOwner(UIWindow *window,BOOL standalone){
    id found=nil;
    if(standalone){
        for(UITabBar *bar in fnLooseBars().allObjects)if(bar.window==window){if(found)return nil;found=bar;}
    }else{
        for(UITabBarController *tabs in fnBoundBottomHosts().allObjects)if(tabs.viewIfLoaded.window==window){if(found)return nil;found=tabs;}
    }
    return found;
}
static NSString *fnBarReadback(id owner){
    if(!owner)return @"未找到已绑定底栏，设置仅保存";
    BOOL standalone=[owner isKindOfClass:UITabBar.class];
    UITabBar *bar=nil;
    if(standalone){
        bar=owner;
        NSDictionary *state=objc_getAssociatedObject(bar,&fnLooseKey);
        if(!state || !fnSameTabList(bar.items,state[@"standaloneItems"]))return @"标签已变，需重新匹配";
    }else{
        UITabBarController *tabs=owner;
        NSDictionary *state=objc_getAssociatedObject(tabs,&bottomBindingKey);
        if(!state || !fnSameTabList(tabs.viewControllers,state[@"last"]))return @"页面已变，需重新匹配";
        bar=tabs.tabBar;
    }
    NSUInteger icons=0,titles=0,badges=0;
    for(UITabBarItem *item in bar.items){if(item.image && item.selectedImage)icons++;if(item.title.length)titles++;if(item.badgeValue)badges++;}
    NSUInteger count=bar.items.count;
    FNValues v=FNReadSettings();FNGlassMode mode=FNReadGlassMode();
    BOOL blur=bar.standardAppearance.backgroundEffect!=nil;
    BOOL match=count && icons==(fnGlassShowsIcon(mode)?count:0) && titles==(fnGlassShowsText(mode)?count:0) && blur==(v.material>0);
    NSString *check=!v.enabled?@"玻璃关闭":match?@"样式字段吻合":@"样式字段不符";
    return [NSString stringWithFormat:@"底栏 %lu 项 · 图标 %lu · 文字 %lu · 角标 %lu · 模糊%@\n%@%@",(unsigned long)count,(unsigned long)icons,(unsigned long)titles,(unsigned long)badges,blur?@"开":@"关",check,standalone?@"；不控制隐藏和启动页":@""];
}
#endif
