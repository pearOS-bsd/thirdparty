#import <Foundation/Foundation.h>
#import <NaturalLanguage/NaturalLanguage.h>
/* one UTF-8 string per input line; prints: tokenizer<TAB>linguisticTagger<TAB>recognizer */
int main(int argc, char **argv) {
  @autoreleasepool {
    static char buf[1 << 16];
    int api = argc > 1 ? atoi(argv[1]) : 7;
    while (fgets(buf, sizeof buf, stdin)) { @autoreleasepool {
      buf[strcspn(buf, "\n")] = 0;
      NSString *s = [NSString stringWithUTF8String:buf];
      NSString *a = nil, *b = nil, *c = nil;
      if (s.length) {
        if (api & 1) a = CFBridgingRelease(CFStringTokenizerCopyBestStringLanguage((__bridge CFStringRef)s, CFRangeMake(0, s.length)));
        if (api & 2) b = [NSLinguisticTagger dominantLanguageForString:s];
        if (api & 4) c = [NLLanguageRecognizer dominantLanguageForString:s];
      }
      printf("%s\t%s\t%s\n", a ? a.UTF8String : "-", b ? b.UTF8String : "-", c ? c.UTF8String : "-");
      fflush(stdout);
    } }
  }
  return 0;
}
