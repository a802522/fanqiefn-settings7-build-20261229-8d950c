#pragma once
#import <UIKit/UIKit.h>
#import "ConfigRules.h"

// A menu for a host-owned parameter page. No defaults, hooks or navigation dependencies.
typedef void (^FNDockModeChanged)(FNGlassMode mode);
static inline NSString *fnDockModeTitle(FNGlassMode mode){
    switch(mode){
        case FNGlassIconOnly:return @"图标";
        case FNGlassTextOnly:return @"文字";
        case FNGlassTextAndIcon:return @"图文";
    }
    return @"图文";
}
static inline void fnUpdateDockMenu(UIButton *button,UILabel *value,FNGlassMode selected,FNDockModeChanged changed){
    value.text=fnDockModeTitle(selected);
    button.accessibilityValue=value.text;
    NSMutableArray<UIAction *> *items=[NSMutableArray arrayWithCapacity:3];
    __weak UIButton *weakButton=button;
    __weak UILabel *weakValue=value;
    for(NSNumber *number in @[@(FNGlassIconOnly),@(FNGlassTextOnly),@(FNGlassTextAndIcon)]){
        FNGlassMode mode=(FNGlassMode)number.intValue;
        UIAction *item=[UIAction actionWithTitle:fnDockModeTitle(mode) image:nil identifier:nil handler:^(UIAction *action){
            UIButton *row=weakButton;
            if(!row || mode==selected)return;
            fnUpdateDockMenu(row,weakValue,mode,changed);
            if(changed)changed(mode);
        }];
        item.state=mode==selected?UIMenuElementStateOn:UIMenuElementStateOff;
        [items addObject:item];
    }
    button.menu=[UIMenu menuWithTitle:@"" children:items];
}
static inline UIButton *FNMakeDockModeMenu(FNGlassMode initial,FNDockModeChanged changed){
    UIButton *button=[UIButton buttonWithType:UIButtonTypeCustom];
    button.accessibilityIdentifier=@"glass.displayMode";
    button.accessibilityLabel=@"Dock 栏显示方式";
    button.accessibilityHint=@"轻点选择显示方式";
    button.showsMenuAsPrimaryAction=YES;
    button.backgroundColor=UIColor.secondarySystemGroupedBackgroundColor;
    button.layer.cornerRadius=12;
    UILabel *title=[UILabel new],*value=[UILabel new];
    title.text=button.accessibilityLabel;
    title.textColor=UIColor.labelColor;
    value.textColor=UIColor.secondaryLabelColor;
    value.textAlignment=NSTextAlignmentRight;
    for(UILabel *label in @[title,value]){
        label.font=[UIFont preferredFontForTextStyle:UIFontTextStyleBody];
        label.adjustsFontForContentSizeCategory=YES;
        label.numberOfLines=0;
    }
    [value setContentHuggingPriority:UILayoutPriorityDefaultHigh forAxis:UILayoutConstraintAxisHorizontal];
    [value setContentCompressionResistancePriority:UILayoutPriorityDefaultHigh+1 forAxis:UILayoutConstraintAxisHorizontal];
    UIImageView *arrow=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"chevron.down"]];
    arrow.contentMode=UIViewContentModeScaleAspectFit;
    arrow.tintColor=UIColor.secondaryLabelColor;
    UIStackView *line=[[UIStackView alloc] initWithArrangedSubviews:@[title,value,arrow]];
    line.axis=UILayoutConstraintAxisHorizontal;
    line.alignment=UIStackViewAlignmentCenter;
    line.spacing=8;
    line.userInteractionEnabled=NO;
    line.accessibilityElementsHidden=YES;
    line.translatesAutoresizingMaskIntoConstraints=NO;
    [button addSubview:line];
    [NSLayoutConstraint activateConstraints:@[
        [button.heightAnchor constraintGreaterThanOrEqualToConstant:50],
        [arrow.widthAnchor constraintEqualToConstant:14],
        [line.leadingAnchor constraintEqualToAnchor:button.leadingAnchor constant:16],
        [line.trailingAnchor constraintEqualToAnchor:button.trailingAnchor constant:-16],
        [line.topAnchor constraintEqualToAnchor:button.topAnchor constant:12],
        [line.bottomAnchor constraintEqualToAnchor:button.bottomAnchor constant:-12]]];
    fnUpdateDockMenu(button,value,fnGlassModeValid(initial)?initial:FNGlassTextAndIcon,changed);
    return button;
}
