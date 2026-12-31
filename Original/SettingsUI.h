#pragma once
#import "FNGlassPreviewView.h"
#import "FNGlassSettingsCard.h"
#import "LocalTextFile.h"
// Included by FNConfigFileOperation.m. Use UIKit controllers, no extra runtime classes.
static UIStackView *fnScreenWithKeyboard(UIViewController *page,NSString *title,BOOL tracksKeyboard){
    page.title=title;
    page.view.backgroundColor=UIColor.systemGroupedBackgroundColor;
    UIScrollView *scroll=[UIScrollView new];
    scroll.translatesAutoresizingMaskIntoConstraints=NO;
    [page.view addSubview:scroll];
    UIStackView *stack=[UIStackView new];
    stack.axis=UILayoutConstraintAxisVertical;
    stack.spacing=12;
    stack.translatesAutoresizingMaskIntoConstraints=NO;
    [scroll addSubview:stack];
    UILayoutGuide *safe=page.view.safeAreaLayoutGuide,*content=scroll.contentLayoutGuide;
    NSLayoutYAxisAnchor *bottom=tracksKeyboard?page.view.keyboardLayoutGuide.topAnchor:safe.bottomAnchor;
    [NSLayoutConstraint activateConstraints:@[
        [scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [scroll.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [scroll.bottomAnchor constraintEqualToAnchor:bottom],
        [stack.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:16],
        [stack.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-16],
        [stack.topAnchor constraintEqualToAnchor:content.topAnchor constant:18],
        [stack.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-28],
        [stack.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-32]
    ]];
    return stack;
}
static UIStackView *fnScreen(UIViewController *page,NSString *title){
    return fnScreenWithKeyboard(page,title,NO);
}
static UILabel *fnLabel(NSString *text,UIFontTextStyle style){
    UILabel *label=[UILabel new];
    label.text=text;
    label.font=[UIFont preferredFontForTextStyle:style];
    label.adjustsFontForContentSizeCategory=YES;
    label.numberOfLines=0;
    label.textColor=[style isEqual:UIFontTextStyleBody]?UIColor.labelColor:UIColor.secondaryLabelColor;
    return label;
}
static UIButton *fnButton(NSString *title,NSString *symbol,void (^action)(void)){
    UIButtonConfiguration *c=[UIButtonConfiguration filledButtonConfiguration];
    c.title=title;
    c.image=[UIImage systemImageNamed:symbol];
    c.imagePadding=10;
    c.baseForegroundColor=UIColor.labelColor;
    c.baseBackgroundColor=UIColor.secondarySystemGroupedBackgroundColor;
    c.cornerStyle=UIButtonConfigurationCornerStyleLarge;
    UIButton *b=[UIButton buttonWithConfiguration:c primaryAction:nil];
    b.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeading;
    [b.heightAnchor constraintGreaterThanOrEqualToConstant:50].active=YES;
    [b addAction:[UIAction actionWithHandler:^(UIAction *sender){action();}] forControlEvents:UIControlEventTouchUpInside];
    return b;
}
static void fnShow(UIViewController *host,UIViewController *next){
    if(!host || host.presentedViewController)return;
    if(host.navigationController){[host.navigationController pushViewController:next animated:YES];return;}
    __weak UIViewController *weakPage=next;
    if(!next.navigationItem.rightBarButtonItem){
        next.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone primaryAction:[UIAction actionWithHandler:^(UIAction *a){
            [weakPage dismissViewControllerAnimated:YES completion:nil];
        }]];
    }
    [host presentViewController:[[UINavigationController alloc] initWithRootViewController:next] animated:YES completion:nil];
}
static FNGlassPreviewView *fnPreview(UIStackView *stack){
    FNGlassPreviewView *view=[[FNGlassPreviewView alloc] initWithSelection:YES];
    NSLayoutConstraint *height=[view.heightAnchor constraintEqualToConstant:130];
    height.priority=999; // A hidden arranged subview must be able to collapse.
    height.active=YES;
    [stack addArrangedSubview:view];
    return view;
}
static void fnSlider(UIStackView *stack,NSString *title,int value,BOOL material,FNGlassPreviewView *preview){
    UILabel *label=fnLabel(@"",UIFontTextStyleBody);
    UISlider *slider=[UISlider new];
    slider.minimumValue=0;slider.maximumValue=100;slider.value=value;
    slider.accessibilityLabel=title;
    void (^update)(UISlider *)=^(UISlider *s){
        int percent=(int)(s.value+0.5f);
        s.accessibilityValue=[NSString stringWithFormat:@"%d%%",percent];
        label.text=[NSString stringWithFormat:@"%@  ·  %@",title,s.accessibilityValue];
        FNPreviewSetDraft(preview,material,percent);
    };
    update(slider);
    [slider addAction:[UIAction actionWithHandler:^(UIAction *a){update(a.sender);}] forControlEvents:UIControlEventValueChanged];
    FNGlassSettingsCard *card=[[FNGlassSettingsCard alloc] initWithControls:@[label,slider]];
    [card.heightAnchor constraintEqualToConstant:[card arrangeWidth:300 apply:NO]].active=YES;
    [stack addArrangedSubview:card];
}
static void fnChoiceMessage(UIViewController *page,NSString *message);
#import "FNDockModeMenu.h"
static UIViewController *fnParameters(UIViewController *main){
    NSDictionary *initial=fnCurrent();
    UIViewController *page=[UIViewController new];
    UIStackView *stack=fnScreen(page,@"液态玻璃参数调节");
    FNGlassPreviewView *view=fnPreview(stack);
    __block FNGlassMode draftMode=fnGlassMode(initial);
    FNPreviewSetMode(view,draftMode);
    UIButton *dockMenu=FNMakeDockModeMenu(draftMode,^(FNGlassMode mode){
        draftMode=mode;
        FNPreviewSetMode(view,mode);
    });
    [stack addArrangedSubview:dockMenu];
    FNValues v=fnGlass(initial);
    fnSlider(stack,@"玻璃材质",v.material,YES,view);
    fnSlider(stack,@"选中效果",v.selection,NO,view);
    [stack addArrangedSubview:fnLabel(@"点「Dock 栏显示方式」选择样式，预览会同步更新。点完成保存，直接返回放弃本次调整。",UIFontTextStyleFootnote)];
    __weak UIViewController *weakMain=main,*weakPage=page;
    page.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone primaryAction:[UIAction actionWithHandler:^(UIAction *a){
        UIViewController *shown=weakPage;
        NSDictionary *draft=@{@"material":@(FNPreviewGetDraft(view,YES)),
            @"selection":@(FNPreviewGetDraft(view,NO)),FNGlassModeKey:@(draftMode)};
        NSDictionary *current=fnCurrent();
        NSDictionary *patch=fnGlassDraftPatch(initial,current,draft);
        if(!patch){
            fnChoiceMessage(shown,@"你调整的参数已在其他页面更改。本次未保存，请返回后重新打开参数页核对。");
            return;
        }
        if(patch.count){
            NSDictionary *next=fnCombined(current,patch,NO);
            if(!next){fnChoiceMessage(shown,@"参数无效，请检查显示方式和强度。");return;}
            fnApplyConfig(weakMain,current,next);
        }else fnRefreshPage(weakMain);
        if(shown.navigationController.viewControllers.firstObject==shown)
            [shown dismissViewControllerAnimated:YES completion:nil];
        else [shown.navigationController popViewControllerAnimated:YES];
    }]];
    page.navigationItem.rightBarButtonItem.accessibilityIdentifier=@"fn.save";
    return page;
}
static char startSummaryKey,startButtonKey,readbackKey;
static NSString *fnStartSummary(NSDictionary *state){
    return fnLaunchLabel([state[FNStart] unsignedIntegerValue]);
}
static void fnRefreshPage(UIViewController *page){
    if(!page)return;
    NSDictionary *state=fnCurrent();
    void (^readback)(void)=objc_getAssociatedObject(page,&readbackKey);
    if(readback)readback();
    UILabel *summary=objc_getAssociatedObject(page,&startSummaryKey);
    UIButton *startButton=objc_getAssociatedObject(page,&startButtonKey);
    summary.text=fnStartSummary(state);
    startButton.accessibilityValue=summary.text;
    NSDictionary<NSString *,UISwitch *> *controls=objc_getAssociatedObject(page,&controlsKey);
    for(NSString *key in controls){
        UISwitch *control=controls[key];
        control.on=[state[key] boolValue];
        control.enabled=[key isEqualToString:@"master"] || [state[@"master"] boolValue];
    }
}
static UIStackView *fnCard(UIStackView *stack){
    UIStackView *card=[UIStackView new];
    card.axis=UILayoutConstraintAxisVertical;
    card.backgroundColor=UIColor.secondarySystemGroupedBackgroundColor;
    card.layer.cornerRadius=8;card.clipsToBounds=YES;
    [stack addArrangedSubview:card];
    return card;
}
static void fnHeading(UIStackView *stack,NSString *title){
    UILabel *heading=fnLabel(title,UIFontTextStyleSubheadline);
    heading.font=[UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    heading.accessibilityTraits|=UIAccessibilityTraitHeader;
    UIStackView *inset=[[UIStackView alloc] initWithArrangedSubviews:@[heading]];
    inset.layoutMarginsRelativeArrangement=YES;
    inset.layoutMargins=UIEdgeInsetsMake(8,16,0,16);
    [stack addArrangedSubview:inset];
}
static UIStackView *fnLine(UIStackView *card,NSString *title){
    UILabel *name=fnLabel(title,UIFontTextStyleBody);
    name.font=[UIFont systemFontOfSize:15];
    UIStackView *line=[[UIStackView alloc] initWithArrangedSubviews:@[name]];
    line.alignment=UIStackViewAlignmentCenter;line.spacing=8;
    line.layoutMarginsRelativeArrangement=YES;
    line.layoutMargins=UIEdgeInsetsMake(6,20,6,20);
    NSLayoutConstraint *height=[line.heightAnchor constraintGreaterThanOrEqualToConstant:50];
    height.priority=999; height.active=YES;
    if(card.arrangedSubviews.count){
        UIView *hairline=[UIView new];hairline.backgroundColor=UIColor.separatorColor;
        hairline.translatesAutoresizingMaskIntoConstraints=NO;
        [line addSubview:hairline];
        [NSLayoutConstraint activateConstraints:@[
            [hairline.topAnchor constraintEqualToAnchor:line.topAnchor],
            [hairline.leadingAnchor constraintEqualToAnchor:line.leadingAnchor constant:20],
            [hairline.trailingAnchor constraintEqualToAnchor:line.trailingAnchor],
            [hairline.heightAnchor constraintEqualToConstant:0.5]]];
    }
    [card addArrangedSubview:line];
    return line;
}
static void fnToggle(UIViewController *page,UIStackView *card,NSString *title,NSString *key){
    UIStackView *line=fnLine(card,title);
    UISwitch *toggle=[UISwitch new];
    toggle.accessibilityLabel=title;
    toggle.accessibilityIdentifier=[@"fn.switch." stringByAppendingString:key];
    toggle.onTintColor=[UIColor colorWithRed:1 green:0.4 blue:0.13 alpha:1];
    toggle.transform=CGAffineTransformMakeScale(.72,.68);
    [line addArrangedSubview:toggle];
    NSMutableDictionary *controls=objc_getAssociatedObject(page,&controlsKey);
    controls[key]=toggle;
    __weak UIViewController *weakPage=page;
    [toggle addAction:[UIAction actionWithHandler:^(UIAction *action){
        UISwitch *sender=action.sender;
        fnCommit(weakPage,@{key:sender.isOn?@YES:@NO},NO);
    }] forControlEvents:UIControlEventValueChanged];
}
static UIStackView *fnLink(UIStackView *card,NSString *title,NSString *detail,void (^tap)(UIImageView *)){
    UIStackView *line=fnLine(card,title);
    if(detail.length){
        UILabel *value=fnLabel(detail,UIFontTextStyleSubheadline);
        value.textAlignment=NSTextAlignmentRight;
        [line addArrangedSubview:value];
    }
    UIImageView *arrow=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"chevron.right"]];
    arrow.tintColor=UIColor.tertiaryLabelColor;
    arrow.contentMode=UIViewContentModeScaleAspectFit;
    [arrow.widthAnchor constraintEqualToConstant:10].active=YES;
    [line addArrangedSubview:arrow];
    UIButton *hit=[UIButton buttonWithType:UIButtonTypeCustom];
    hit.accessibilityLabel=title;hit.accessibilityValue=detail;
    if([title isEqual:@"默认启动页"])hit.accessibilityIdentifier=@"fn.start";
    if([title isEqual:@"书城顶部导航隐藏"])hit.accessibilityIdentifier=@"fn.top";
    if([title isEqual:@"底部导航隐藏"])hit.accessibilityIdentifier=@"fn.bottom";
    if([title isEqual:@"液态玻璃参数调节"])hit.accessibilityIdentifier=@"fn.parameters";
    hit.translatesAutoresizingMaskIntoConstraints=NO;
    [line addSubview:hit];
    [NSLayoutConstraint activateConstraints:@[
        [hit.topAnchor constraintEqualToAnchor:line.topAnchor],
        [hit.bottomAnchor constraintEqualToAnchor:line.bottomAnchor],
        [hit.leadingAnchor constraintEqualToAnchor:line.leadingAnchor],
        [hit.trailingAnchor constraintEqualToAnchor:line.trailingAnchor]]];
    [hit addAction:[UIAction actionWithHandler:^(UIAction *action){tap(arrow);}] forControlEvents:UIControlEventTouchUpInside];
    return line;
}
static void fnChoiceMessage(UIViewController *page,NSString *message){
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"设置未保存" message:message preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"好" style:UIAlertActionStyleCancel handler:nil]];
    [page presentViewController:a animated:YES completion:nil];
}
static UIViewController *fnLocalTextExportPage(void){
    UIViewController *page=[UIViewController new];
    // Keep the scroll viewport clear of the keyboard so the export control remains reachable.
    UIStackView *stack=fnScreenWithKeyboard(page,@"本地文本导出",YES);
    UIScrollView *scroll=(UIScrollView *)stack.superview;
    scroll.keyboardDismissMode=UIScrollViewKeyboardDismissModeInteractive;
    [stack addArrangedSubview:fnLabel(@"输入或粘贴你有权使用的文本。仅导出当前输入的内容，不读取书架或阅读记录。UTF-8 TXT，上限 1 MiB。",UIFontTextStyleFootnote)];
    UITextView *editor=[UITextView new];
    editor.accessibilityLabel=@"待导出的文本";
    editor.font=[UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    editor.adjustsFontForContentSizeCategory=YES;
    editor.backgroundColor=UIColor.secondarySystemGroupedBackgroundColor;
    editor.layer.cornerRadius=10;
    editor.textContainerInset=UIEdgeInsetsMake(12,12,12,12);
    [editor.heightAnchor constraintEqualToConstant:210].active=YES;
    [stack addArrangedSubview:editor];
    UILabel *statusLabel=fnLabel(@"",UIFontTextStyleFootnote);
    __weak UIViewController *weakPage=page;
    __weak UITextView *weakEditor=editor;
    __block __weak UIButton *weakShareButton=nil;
    UIButton *button=fnButton(@"生成并分享 TXT",@"square.and.arrow.up",^{
        UIViewController *host=weakPage;
        UITextView *input=weakEditor;
        if(!host.viewIfLoaded.window || host.presentedViewController || !input)return;
        [input resignFirstResponder];
        FNLocalTextStatus status;
        NSURL *file=fnWriteLocalText(input.text,&status);
        if(!file){
            switch(status){
                case FNLocalTextEmpty: statusLabel.text=@"请输入非空文本。";break;
                case FNLocalTextTooLarge: statusLabel.text=@"UTF-8 文本超过 1 MiB，请缩短后重试。";break;
                case FNLocalTextEncoding: statusLabel.text=@"文本无法编码为 UTF-8。";break;
                default: statusLabel.text=@"无法写入文件，请检查设备可用空间。";break;
            }
            UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,statusLabel.text);
            return;
        }
        NSURL *directory=[file URLByDeletingLastPathComponent];
        UIActivityViewController *sheet=[[UIActivityViewController alloc] initWithActivityItems:@[file] applicationActivities:nil];
        UIView *anchor=weakShareButton?:input;
        sheet.popoverPresentationController.sourceView=anchor;
        sheet.popoverPresentationController.sourceRect=anchor.bounds;
        statusLabel.text=@"";
        sheet.completionWithItemsHandler=^(UIActivityType type,BOOL completed,NSArray *items,NSError *error){
            [NSFileManager.defaultManager removeItemAtURL:directory error:NULL];
            dispatch_async(dispatch_get_main_queue(),^{
                statusLabel.text=error?@"分享未完成，可重试。":completed?@"已将文件交给所选应用。":@"已取消分享。";
                if(statusLabel.window)UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,statusLabel.text);
            });
        };
        [host presentViewController:sheet animated:YES completion:nil];
    });
    weakShareButton=button;
    [stack addArrangedSubview:button];
    [stack addArrangedSubview:statusLabel];
    return page;
}
static UIViewController *fnNavigationPage(UIViewController *main,NSString *title,NSString *key){
    UIViewController *page=[UIViewController new];
    __weak UIViewController *weakPage=page,*weakMain=main;
    UIStackView *stack=fnScreen(page,title);
    [stack addArrangedSubview:fnLabel([key isEqual:FNBottom]?@"候选项为复刻版暂定值。已绑定的底栏即时更新；未绑定时仅保存设置。":@"顶部导航应用于已绑定项目；默认启动页在下次冷启动时生效。",UIFontTextStyleFootnote)];
    UIStackView *card=fnCard(stack);
    NSDictionary *current=fnCurrent();
    if([key isEqual:FNStart]){
        NSArray *labels=[@[@"跟随 App 设置"] arrayByAddingObjectsFromArray:fnBottomLabels()];
        for(NSUInteger i=0;i<labels.count;i++){
            BOOL hidden=i && !fnValidChoices(0,[current[FNBottom] intValue],(int)i);
            BOOL selected=i==[current[FNStart] unsignedIntegerValue];
            fnLink(card,labels[i],hidden?@"已隐藏":selected?@"当前选择":nil,^(UIImageView *arrow){
                if(!fnCommit(weakMain,@{FNStart:@(i)},NO)){
                    fnChoiceMessage(weakPage,@"请先在底部导航设置中显示该项目。");
                    return;
                }
                UIViewController *shown=weakPage;
                if(shown.navigationController.viewControllers.firstObject==shown)
                    [shown dismissViewControllerAnimated:YES completion:nil];
                else [shown.navigationController popViewControllerAnimated:YES];
            });
        }
    }else{
        NSArray *labels=[key isEqual:FNTop]?fnTopLabels():fnBottomLabels();
        for(NSUInteger i=0;i<labels.count;i++){
#if FN_DEVICE_LAB
            if([key isEqual:FNTop] && !fnHasBoundItem(nil,i))continue;
#endif
            int bit=1<<i;
            UIStackView *line=fnLine(card,labels[i]);
            UISwitch *control=[UISwitch new];
            control.accessibilityIdentifier=[NSString stringWithFormat:@"%@.%lu",key,(unsigned long)i];
            control.accessibilityLabel=[@"隐藏" stringByAppendingString:labels[i]];
            control.onTintColor=[UIColor colorWithRed:1 green:0.4 blue:0.13 alpha:1];
            control.on=([current[key] intValue]&bit)!=0;
            [line addArrangedSubview:control];
            [control addAction:[UIAction actionWithHandler:^(UIAction *action){
                UISwitch *sender=action.sender;
                int before=[fnCurrent()[key] intValue];
                int next=sender.isOn?before|bit:before&~bit;
                if(!fnCommit(weakMain,@{key:@(next)},NO)){
                    [sender setOn:(before&bit)!=0 animated:YES];
                    fnChoiceMessage(weakPage,next==FNAllHidden?@"请至少保留一个导航项。":@"请先更换默认启动页，再隐藏该导航项。");
                }
            }] forControlEvents:UIControlEventValueChanged];
        }
    }
    return page;
}
static void fnGroup(UIViewController *page,UIStackView *stack,NSArray *section){
    UIStackView *card=fnCard(stack);
    NSArray *rows=section[1];
    __weak UIViewController *weakPage=page;
    __weak UIStackView *weakCard=card;
    fnLink(card,section[0],[NSString stringWithFormat:@"%lu 项",(unsigned long)rows.count],^(UIImageView *arrow){
        UIStackView *group=weakCard;
        BOOL expand=group.arrangedSubviews.lastObject.hidden;
        for(UIView *line in group.arrangedSubviews)if(line!=group.arrangedSubviews.firstObject)line.hidden=!expand;
        arrow.transform=CGAffineTransformMakeRotation(expand?1.570796327:0);
    });
    for(NSArray *row in rows){
        NSString *key=row[0],*title=row[1];
        if(key.length)fnToggle(page,card,title,key);
        else {
            NSString *choice=[title isEqual:@"书城顶部导航隐藏"]?FNTop:[title isEqual:@"底部导航隐藏"]?FNBottom:FNStart;
            UIStackView *line=fnLink(card,title,[choice isEqual:FNStart]?fnStartSummary(fnCurrent()):nil,^(UIImageView *arrow){
                fnShow(weakPage,fnNavigationPage(weakPage,title,choice));
            });
            if([choice isEqual:FNStart]){
                objc_setAssociatedObject(page,&startSummaryKey,line.arrangedSubviews[1],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                objc_setAssociatedObject(page,&startButtonKey,line.subviews.lastObject,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
        }
        card.arrangedSubviews.lastObject.hidden=YES;
    }
}
static UIViewController *fnMakeSettingsForOwner(id owner,BOOL navigationAvailable){
    UIViewController *page=[UIViewController new];
    __weak UIViewController *weakPage=page;
    objc_setAssociatedObject(page,&controlsKey,[NSMutableDictionary dictionary],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    UIStackView *stack=fnScreen(page,@"番茄净化");
    stack.spacing=16;
    fnHeading(stack,@"通用设置");
    fnToggle(page,fnCard(stack),@"插件总开关",@"master");
#if FN_DEVICE_LAB
    UILabel *actual=fnLabel(@"",UIFontTextStyleFootnote);
    actual.accessibilityIdentifier=@"fn.readback";
    [stack addArrangedSubview:actual];
    __weak id weakOwner=owner;
    void (^refreshStatus)(void)=^{actual.text=fnBarReadback(weakOwner);};
    if(owner)objc_setAssociatedObject(page,&readbackKey,refreshStatus,OBJC_ASSOCIATION_COPY_NONATOMIC);
    else actual.text=@"未核对底栏，当前仅可预览或保存偏好";
    UIStackView *navigation=fnCard(stack);
    if(owner)fnToggle(page,navigation,@"隐藏底栏角标",@"opt.badge");
    if(navigationAvailable){
    fnLink(navigation,@"底部导航隐藏",nil,^(UIImageView *arrow){fnShow(weakPage,fnNavigationPage(weakPage,@"底部导航隐藏",FNBottom));});
    UIStackView *start=fnLink(navigation,@"默认启动页",fnStartSummary(fnCurrent()),^(UIImageView *arrow){
        fnShow(weakPage,fnNavigationPage(weakPage,@"默认启动页",FNStart));
    });
    objc_setAssociatedObject(page,&startSummaryKey,start.arrangedSubviews[1],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    objc_setAssociatedObject(page,&startButtonKey,start.subviews.lastObject,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    NSUInteger topCount=0;
    for(NSInteger i=0;i<FNChoiceCount;i++)if(fnHasBoundItem(nil,i))topCount++;
    if(topCount)fnLink(navigation,@"书城顶部导航隐藏",nil,^(UIImageView *arrow){
        fnShow(weakPage,fnNavigationPage(weakPage,@"书城顶部导航隐藏",FNTop));
    });
    NSMutableArray *available=[NSMutableArray array];
    NSArray *hiddenSection=fnSections().firstObject;
    for(NSArray *row in hiddenSection[1])if([row[0] length] && fnHasBoundItem(row[0],-1))[available addObject:row];
    if(available.count)fnGroup(page,stack,@[@"已绑定的隐藏项",available]);
    NSMutableArray *behaviors=[NSMutableArray array];
    for(NSArray *section in fnSections())for(NSArray *row in section[1]){
        if(owner && [row[0] isEqual:@"opt.badge"])continue;
        if([row[0] length] && [fnPreferenceHandlers() objectForKey:row[0]])[behaviors addObject:row];
    }
    if(behaviors.count)fnGroup(page,stack,@[@"已注册的交互选项",behaviors]);
    UILabel *note=fnLabel([NSString stringWithFormat:@"已注册控件：顶部 %lu/5，隐藏项 %lu/21。未注册的项目不显示。默认启动页在下次冷启动匹配底栏后应用。未连接时底栏设置仅保存。",(unsigned long)topCount,(unsigned long)available.count],UIFontTextStyleFootnote);
#else
    for(NSArray *section in fnSections())fnGroup(page,stack,section);
    UILabel *note=fnLabel(@"优化与增强类中的开关仅记录本地偏好，未接入番茄小说。会员显示相关开关不会改变账号权益或内容访问权限。",UIFontTextStyleFootnote);
#endif
    UIStackView *footer=[[UIStackView alloc] initWithArrangedSubviews:@[note]];
    footer.layoutMarginsRelativeArrangement=YES;
    footer.layoutMargins=UIEdgeInsetsMake(0,20,8,20);
    [stack addArrangedSubview:footer];
    fnHeading(stack,@"液态玻璃");
    UIStackView *glass=fnCard(stack);
    fnToggle(page,glass,@"启用液态玻璃",@"enabled");
    fnLink(glass,@"液态玻璃参数调节",nil,^(UIImageView *arrow){fnShow(weakPage,fnParameters(weakPage));});
    fnHeading(stack,@"配置备份");
    UIStackView *backup=fnCard(stack);
    fnLink(backup,@"导出配置",@"保存复刻版 JSON",^(UIImageView *arrow){fnPick(weakPage,NO);});
    fnLink(backup,@"导入配置",@"从复刻版 JSON 恢复",^(UIImageView *arrow){fnPick(weakPage,YES);});
    fnLink(backup,@"清除配置",@"插件设置恢复默认值",^(UIImageView *arrow){
        UIAlertController *a=[UIAlertController alertControllerWithTitle:@"清除配置？" message:@"恢复复刻版初始值，仅保留总开关开启，两项强度恢复为 100%。" preferredStyle:UIAlertControllerStyleAlert];
        [a addAction:[UIAlertAction actionWithTitle:@"取消" style:UIAlertActionStyleCancel handler:nil]];
        [a addAction:[UIAlertAction actionWithTitle:@"清除配置" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *x){fnCommit(weakPage,nil,YES);}]];
        [weakPage presentViewController:a animated:YES completion:nil];
    });
    fnHeading(stack,@"本地工具");
    fnLink(fnCard(stack),@"本地文本导出",@"UTF-8 TXT",^(UIImageView *arrow){fnShow(weakPage,fnLocalTextExportPage());});
    [stack addArrangedSubview:fnLabel(@"导航、隐藏项和玻璃效果可在独立样例中验收，尚未接入番茄小说。",UIFontTextStyleFootnote)];
    fnRefreshPage(page);
    return page;
}
UIViewController *FNMakeSettings(void){return fnMakeSettingsForOwner(nil,YES);}
UIButton *FNSettingsEntry(UIViewController *host){
    __weak UIViewController *weakHost=host;
    UIButton *button=fnButton(@"番茄净化",@"gearshape",^{fnShow(weakHost,FNMakeSettings());});
    button.accessibilityIdentifier=@"fn.entry";
    return button;
}

// Only manages the row this adapter created, never an unrelated settings item.
static char entryRowKey;
void FNRemoveSettingsRow(UIStackView *list){
    if(!NSThread.isMainThread || !list)return;
    UIButton *row=objc_getAssociatedObject(list,&entryRowKey);
    if(row && row.superview==list){
        [list removeArrangedSubview:row];
        [row removeFromSuperview];
    }
    objc_setAssociatedObject(list,&entryRowKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
FNEntryStatus FNConnectSettings(UIStackView *list,UIViewController *presenter,
                                UITabBarController *tabs,NSArray<NSNumber *> *slots){
    if(!NSThread.isMainThread || !list || !presenter || list.axis!=UILayoutConstraintAxisVertical)
        return FNEntryInvalid;
    UIButton *old=objc_getAssociatedObject(list,&entryRowKey);
    NSUInteger index=old?[list.arrangedSubviews indexOfObjectIdenticalTo:old]:NSNotFound;
    FNRemoveSettingsRow(list);
    UIButton *row=FNSettingsEntry(presenter);
    [list insertArrangedSubview:row atIndex:index==NSNotFound?list.arrangedSubviews.count:index];
    objc_setAssociatedObject(list,&entryRowKey,row,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!tabs || !FNBindBottomTabs(tabs,slots))return FNEntrySettingsOnly;
    return FNEntryConnected;
}
