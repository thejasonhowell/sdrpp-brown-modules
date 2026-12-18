#import <WebKit/WebKit.h>
#include <string>
#include "page.h"
static NSWindow *window;
static WKWebView *view;
static double tune=0;
@interface BrownMapBridge:NSObject<WKScriptMessageHandler,WKNavigationDelegate>
@end
@implementation BrownMapBridge
-(void)userContentController:(WKUserContentController*)ctrl didReceiveScriptMessage:(WKScriptMessage*)msg {
    if(msg.frameInfo.isMainFrame && [msg.body isKindOfClass:NSNumber.class]) tune=[msg.body doubleValue];
}
-(void)webView:(WKWebView*)v decidePolicyForNavigationAction:(WKNavigationAction*)a decisionHandler:(void (^)(WKNavigationActionPolicy))done {
    done([a.request.URL.scheme isEqual:@"about"]?WKNavigationActionPolicyAllow:WKNavigationActionPolicyCancel);
}
@end
void mapOpen(){
    if(!window){
        WKWebViewConfiguration *cfg=[WKWebViewConfiguration new];
        BrownMapBridge *bridge=[BrownMapBridge new];
        [cfg.userContentController addScriptMessageHandler:bridge name:@"tune"];
        window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1060,700) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
        window.releasedWhenClosed=NO;
        window.title=@"Radio Map  •  SDR++ Brown";
        view=[[WKWebView alloc]initWithFrame:window.contentView.bounds configuration:cfg];
        view.navigationDelegate=bridge;
        view.customUserAgent=@"SDRppBrownRadioMap/1.5 (+https://github.com/thejasonhowell/sdrpp-brown-modules)";
        window.contentView=view;
        [view loadHTMLString:[NSString stringWithUTF8String:mapPage] baseURL:nil];
        [window center];
    }
    [window makeKeyAndOrderFront:nil];
}
bool mapVisible(){return window.visible;}
double mapUpdate(const std::string& data){
    [view evaluateJavaScript:[NSString stringWithFormat:@"window.receive && receive(%s)",data.c_str()] completionHandler:nil];
    double f=tune;tune=0;return f;
}
void mapDispose(){
    [view.configuration.userContentController removeScriptMessageHandlerForName:@"tune"];
    [window close];view=nil;window=nil;tune=0;
}
