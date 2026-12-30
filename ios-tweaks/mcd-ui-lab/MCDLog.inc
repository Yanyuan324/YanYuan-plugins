// V53: local, opt-in diagnostic stream. All producer state is main-thread
// confined; serialized disk batches are immutable and never call UIKit.
// Constructor is the only pre-main-queue producer, before installing hooks.
// No payload, user labels, images, URLs, identifiers or raw pointers.
static BOOL MCDLogEnabled=NO,MCDLogRecording=NO;
static CFTimeInterval MCDLogZero;
static unsigned long long MCDLogSeq;
static unsigned MCDLogNextID=1;
static NSMapTable<id,NSNumber *> *MCDLogIDs;
static NSMutableArray<NSString *> *MCDLogPending;
static NSMutableDictionary<NSString *,NSNumber *> *MCDLogLast;
static dispatch_queue_t MCDLogQueue;
static BOOL MCDLogFlushScheduled=NO;
static NSString * const MCDLogPreferenceKey=@"com.yanyuan.mcd-ui.diagnostic-log.v1";
static NSString *MCDLogFilePath(void){
    return [NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"MCDUILab-diagnostic.log"];
}
static NSString *MCDLogExportPath(void){
    return [NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"MCDUILab-diagnostic-export.txt"];
}
static dispatch_queue_t MCDLogDiskQueue(void){
    if(!MCDLogQueue)MCDLogQueue=dispatch_queue_create("mcd.diagnostic.v64",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_UTILITY,0));
    return MCDLogQueue;
}
// Disk queue only. Retain the original session timestamp when trimming.
// ASCII-only lines, capped by bytes, not by approximate character count.
static NSString *MCDLogPruned(NSString *raw){
    NSMutableArray<NSString *> *lines=[NSMutableArray array];
    NSString *session=nil;
    double cutoff=NSDate.date.timeIntervalSince1970-7*86400;
    for(NSString *line in [raw componentsSeparatedByString:@"\n"]){
        if([line hasPrefix:@"# session epoch="]){
            session=[line substringFromIndex:16].doubleValue>=cutoff?line:nil;
            if(session)[lines addObject:session];
        }else if(session&&line.length){[lines addObject:line];}
    }
    NSUInteger bytes=0,start=lines.count;
    for(NSUInteger i=lines.count;i>0;i--){
        NSUInteger n=[lines[i-1] lengthOfBytesUsingEncoding:NSUTF8StringEncoding]+1;
        if(bytes+n>480*1024)break;
        bytes+=n;start=i-1;
    }
    if(start==lines.count)return @"";
    NSMutableArray *tail=[[lines subarrayWithRange:NSMakeRange(start,lines.count-start)] mutableCopy];
    if(![tail.firstObject hasPrefix:@"# session epoch="]){
        for(NSUInteger i=start;i>0;i--){
            if([lines[i-1] hasPrefix:@"# session epoch="]){[tail insertObject:lines[i-1] atIndex:0];break;}
        }
    }
    return [[tail componentsJoinedByString:@"\n"] stringByAppendingString:@"\n"];
}
static void MCDLogFlushAsync(void){
    if(!MCDLogPending.count)return;
    NSString *batch=[[MCDLogPending componentsJoinedByString:@"\n"] stringByAppendingString:@"\n"];
    [MCDLogPending removeAllObjects];
    dispatch_async(MCDLogDiskQueue(),^{
        NSString *path=MCDLogFilePath();
        NSString *old=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil]?:@"";
        NSString *combined=[old stringByAppendingString:batch];
        [MCDLogPruned(combined) writeToFile:path atomically:YES encoding:NSUTF8StringEncoding error:nil];
    });
}
static void MCDLogAppend(NSString *line){
    if(!MCDLogPending)MCDLogPending=[NSMutableArray array];
    [MCDLogPending addObject:line];
    if(MCDLogPending.count>=32){MCDLogFlushAsync();return;}
    if(!MCDLogFlushScheduled){
        MCDLogFlushScheduled=YES;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,500*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            MCDLogFlushScheduled=NO;
            MCDLogFlushAsync();
        });
    }
}
static unsigned MCDLogID(id object){
    if(!object)return 0;
    if(!MCDLogIDs)MCDLogIDs=[NSMapTable mapTableWithKeyOptions:NSPointerFunctionsWeakMemory|NSPointerFunctionsObjectPointerPersonality valueOptions:NSPointerFunctionsStrongMemory];
    NSNumber *n=[MCDLogIDs objectForKey:object];
    if(!n){n=@(MCDLogNextID++);[MCDLogIDs setObject:n forKey:object];}
    return n.unsignedIntValue;
}
// All names below are fixed literals at call sites, never app strings.
// Values a/b/c are enum values or aggregate counts, not geometry/user data.
static void MCDLogRecord(NSString *event,id object,NSInteger a,NSInteger b,NSInteger c,BOOL throttle){
    if(!MCDLogRecording||!NSThread.isMainThread)return;
    unsigned oid=MCDLogID(object);
    CFTimeInterval now=CACurrentMediaTime();
    if(throttle){
        if(!MCDLogLast)MCDLogLast=[NSMutableDictionary dictionary];
        NSString *key=[NSString stringWithFormat:@"%@:%u:%ld:%ld:%ld",event,oid,(long)a,(long)b,(long)c];
        NSNumber *last=MCDLogLast[key];
        if(last&&now-last.doubleValue<1.0)return;
        if(MCDLogLast.count>=512)[MCDLogLast removeAllObjects];
        MCDLogLast[key]=@(now);
    }
    NSString *name=object?NSStringFromClass(object_getClass(object)):@"-";
    NSMutableString *safe=[NSMutableString string];
    for(NSUInteger i=0;i<name.length&&safe.length<64;i++){
        unichar ch=[name characterAtIndex:i];
        if((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_'||ch=='.')[safe appendFormat:@"%C",ch];
    }
    MCDLogAppend([NSString stringWithFormat:@"%llu %lld %@ id=%u cls=%@ a=%ld b=%ld c=%ld",
        ++MCDLogSeq,(long long)llround(MAX(0,(now-MCDLogZero)*1000)),event,oid,safe,(long)a,(long)b,(long)c]);
}
static void MCDLogBegin(BOOL cold){
    MCDLogRecording=YES;MCDLogZero=CACurrentMediaTime();MCDLogSeq=0;
    [MCDLogLast removeAllObjects];
    MCDLogAppend([NSString stringWithFormat:@"# session epoch=%lld build=64",(long long)NSDate.date.timeIntervalSince1970]);
    MCDLogAppend([NSString stringWithFormat:@"%llu 0 %@ id=0 cls=- a=0 b=0 c=0",++MCDLogSeq,cold?@"constructor":@"log_start"]);
}
static void MCDLogLoadEarly(void){
    id raw=[NSUserDefaults.standardUserDefaults objectForKey:MCDLogPreferenceKey];
    MCDLogEnabled=[raw isKindOfClass:NSDictionary.class]&&[raw[@"enabled"] isKindOfClass:NSNumber.class]&&[raw[@"enabled"] boolValue];
    if(MCDLogEnabled)MCDLogBegin(YES);
}
static void MCDLogSetEnabled(BOOL on){
    MCDLogEnabled=on;
    [NSUserDefaults.standardUserDefaults setObject:@{@"enabled":@(on)} forKey:MCDLogPreferenceKey];
    if(on&&!MCDLogRecording)MCDLogBegin(NO);
    if(!on&&MCDLogRecording){
        MCDLogRecord(@"log_stop",nil,0,0,0,NO);MCDLogRecording=NO;MCDLogFlushAsync();
    }
}
static void MCDLogStop(void){
    // Stop now, but keep user's switch armed for next cold start.
    if(!MCDLogRecording)return;
    MCDLogRecord(@"log_stop",nil,0,0,0,NO);MCDLogRecording=NO;MCDLogFlushAsync();
}
static void MCDLogClear(void){
    [MCDLogPending removeAllObjects];[MCDLogLast removeAllObjects];
    dispatch_async(MCDLogDiskQueue(),^{
        [NSFileManager.defaultManager removeItemAtPath:MCDLogFilePath() error:nil];
        [NSFileManager.defaultManager removeItemAtPath:MCDLogExportPath() error:nil];
    });
    // All queued writes precede deletion, and new writes follow it, on one FIFO.
    if(MCDLogRecording)MCDLogBegin(NO);
}
static NSString *MCDLogSnapshotText(void){
    MCDLogFlushAsync();
    __block NSString *contents;
    dispatch_sync(MCDLogDiskQueue(),^{
        contents=MCDLogPruned([NSString stringWithContentsOfFile:MCDLogFilePath() encoding:NSUTF8StringEncoding error:nil]?:@"");
    });
    return [NSString stringWithFormat:@"MCDUILab diagnostic log v56 recording=%d\n%@\nfields: page_event a=page(0 home/1 mine/2 tabs) b=event enum; mine_list_* a=mapped b=hidden c=invalid or reason; observe_stop a=page b=reason c=cards-only(1); marketing_role_hide a=section b=row c=was-visible; mine_item_restore a=kind b=reason mask (1 target,2 eligibility,4 ownership) c=hidden; skin_image_replaced a=pane(0/1/header2) b=prior ownership c=had image; badge_restore_layout a=intact b=repaired c=hits; mine_map_row a=kind b=section c=row; mine_list_invalidated c=1 reload/2 data source/3 reconfigure/4 batch/5 other; marketing_role_reject a=1 table/2 path/3 geometry; cold_frame_mask a=missing enabled bits 1 marketing 2 yellow 4 shortcuts 8 skin 16 tabs; cover_end a=1 ready/2 leave/3 resign/4 timeout/5 first touch or safe clip exit b=duration ms; home_frame_state a=model hidden missing b=presentation exposed bits 1 marketing 2 yellow 4 shortcuts c=1 skin canvas missing 2 header cover missing 4 shield present; mine_frame_state a=missing readiness b=prize/wallet presentation bits c=shield present; mine_header_state a=profile height b=body cut c=cover intersects header(1 error); mine_body_clip a=profile height b=body cut c=body height\n",MCDLogRecording,contents];
}
static NSURL *MCDLogExportURL(void){
    NSString *text=MCDLogSnapshotText();
    NSString *path=MCDLogExportPath();
    return [text writeToFile:path atomically:YES encoding:NSUTF8StringEncoding error:nil]?[NSURL fileURLWithPath:path]:nil;
}
