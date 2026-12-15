// SPDX-License-Identifier: BSD-2-Clause
// Apple's Foundation and CoreFoundation on top of the libicucore under test:
// the frameworks in the shared cache bind to ours when dyld overrides it.
#import <Foundation/Foundation.h>
#include <mach-o/dyld.h>
#include <string.h>

int main(void) {
	@autoreleasepool {
		for (uint32_t i = 0; i < _dyld_image_count(); i++) {
			const char *n = _dyld_get_image_name(i);
			if (strstr(n, "libicucore")) fprintf(stderr, "libicucore: %s\n", n);
		}
		NSDate *when = [NSDate dateWithTimeIntervalSince1970:1796039999];
		for (NSString *ident in @[ @"en_US", @"ro_RO", @"ja_JP", @"ar_EG", @"zh_Hans_CN", @"de_CH", @"hi_IN", @"th_TH" ]) {
			NSLocale *loc = [NSLocale localeWithLocaleIdentifier:ident];
			NSDateFormatter *df = [NSDateFormatter new];
			df.locale = loc;
			df.timeZone = [NSTimeZone timeZoneWithName:@"Europe/Bucharest"];
			for (int s = NSDateFormatterShortStyle; s <= NSDateFormatterFullStyle; s++) {
				df.dateStyle = df.timeStyle = s;
				printf("date %s %d %s\n", ident.UTF8String, s, [df stringFromDate:when].UTF8String);
			}
			NSNumberFormatter *nf = [NSNumberFormatter new];
			nf.locale = loc;
			for (int s = NSNumberFormatterDecimalStyle; s <= NSNumberFormatterSpellOutStyle; s++) {
				nf.numberStyle = s;
				printf("num %s %d %s\n", ident.UTF8String, s, [nf stringFromNumber:@-1234567.5].UTF8String);
			}
			printf("name %s %s\n", ident.UTF8String, [loc localizedStringForLocaleIdentifier:@"ro_MD"].UTF8String);
			NSArray *words = @[ @"zebra", @"ăla", @"ala", @"öl", @"file10", @"file9", @"Zed" ];
			NSArray *sorted = [words sortedArrayUsingComparator:^(NSString *a, NSString *b) {
				return [a compare:b options:NSNumericSearch range:NSMakeRange(0, a.length) locale:loc];
			}];
			printf("sort %s %s\n", ident.UTF8String, [sorted componentsJoinedByString:@" "].UTF8String);
			printf("upper %s %s\n", ident.UTF8String, [@"istanbul straße" uppercaseStringWithLocale:loc].UTF8String);
			NSMeasurementFormatter *mf = [NSMeasurementFormatter new];
			mf.locale = loc;
			NSMeasurement *m = [[NSMeasurement alloc] initWithDoubleValue:5.5 unit:[NSUnitLength kilometers]];
			printf("measure %s %s\n", ident.UTF8String, [mf stringFromMeasurement:m].UTF8String);
			NSRelativeDateTimeFormatter *rf = [NSRelativeDateTimeFormatter new];
			rf.locale = loc;
			printf("relative %s %s\n", ident.UTF8String, [rf localizedStringFromTimeInterval:-90000].UTF8String);
			printf("list %s %s\n", ident.UTF8String, [[NSListFormatter new] stringFromItems:@[ @"a", @"b", @"c" ]].UTF8String);
		}
		NSString *text = @"Ana are mere. 東京都に住んでいます。 สวัสดีชาวโลก";
		[text enumerateSubstringsInRange:NSMakeRange(0, text.length) options:NSStringEnumerationByWords
			usingBlock:^(NSString *w, NSRange r, NSRange e, BOOL *stop) { printf("word %s\n", w.UTF8String); }];
		NSRegularExpression *re = [NSRegularExpression regularExpressionWithPattern:@"\\p{Lu}\\w+" options:0 error:NULL];
		for (NSTextCheckingResult *r in [re matchesInString:text options:0 range:NSMakeRange(0, text.length)])
			printf("match %lu %lu\n", (unsigned long)r.range.location, (unsigned long)r.range.length);
	}
	return 0;
}
