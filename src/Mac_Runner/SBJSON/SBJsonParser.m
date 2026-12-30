#import "SBJsonParser.h"
#include <ctype.h>
#include <string.h>

@interface SBJsonParser ()

- (BOOL)scanValue:(NSObject **)o;
- (BOOL)scanRestOfArray:(NSMutableArray **)o;
- (BOOL)scanRestOfDictionary:(NSMutableDictionary **)o;
- (BOOL)scanRestOfNull:(NSNull **)o;
- (BOOL)scanRestOfFalse:(NSNumber **)o;
- (BOOL)scanRestOfTrue:(NSNumber **)o;
- (BOOL)scanRestOfString:(NSMutableString **)o;
- (BOOL)scanNumber:(NSNumber **)o;
- (BOOL)scanHexQuad:(unichar *)x;
- (BOOL)scanUnicodeChar:(unichar *)x;
- (BOOL)scanIsAtEnd;

@end

#define skipWhitespace(c) while (isspace((unsigned char)*(c))) (c)++
#define skipDigits(c) while (isdigit((unsigned char)*(c))) (c)++

@implementation SBJsonParser

static char ctrl[0x22];

+ (void)initialize
{
    ctrl[0] = '\"';
    ctrl[1] = '\\';
    for (int i = 1; i < 0x20; i++) {
        ctrl[i + 1] = (char)i;
    }
    ctrl[0x21] = 0;
}

- (id)fragmentWithString:(NSString *)repr
{
    [self clearErrorTrace];

    if (!repr) {
        [self addErrorWithCode:EINPUT description:@"Input was 'nil'"];
        return nil;
    }

    depth = 0;
    c = [repr UTF8String];

    id o = nil;
    if (![self scanValue:&o]) {
        return nil;
    }

    if (![self scanIsAtEnd]) {
        [self addErrorWithCode:ETRAILGARBAGE description:@"Garbage after JSON"];
        return nil;
    }

    NSAssert1(o, @"Should have a valid object from %@", repr);
    return o;
}

- (id)objectWithString:(NSString *)repr
{
    id o = [self fragmentWithString:repr];
    if (!o) {
        return nil;
    }

    if (![o isKindOfClass:[NSDictionary class]] && ![o isKindOfClass:[NSArray class]]) {
        [self addErrorWithCode:EFRAGMENT description:@"Valid fragment, but not JSON"];
        return nil;
    }

    return o;
}

- (BOOL)scanValue:(NSObject **)o
{
    skipWhitespace(c);

    switch (*c++) {
        case '{':
            return [self scanRestOfDictionary:(NSMutableDictionary **)o];
        case '[':
            return [self scanRestOfArray:(NSMutableArray **)o];
        case '"':
            return [self scanRestOfString:(NSMutableString **)o];
        case 'f':
            return [self scanRestOfFalse:(NSNumber **)o];
        case 't':
            return [self scanRestOfTrue:(NSNumber **)o];
        case 'n':
            return [self scanRestOfNull:(NSNull **)o];
        case '-':
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            c--;
            return [self scanNumber:(NSNumber **)o];
        case '+':
            [self addErrorWithCode:EPARSENUM description:@"Leading + disallowed in number"];
            return NO;
        case 0:
            [self addErrorWithCode:EEOF description:@"Unexpected end of string"];
            return NO;
        default:
            [self addErrorWithCode:EPARSE description:@"Unrecognised leading character"];
            return NO;
    }
}

- (BOOL)scanRestOfTrue:(NSNumber **)o
{
    if (!strncmp(c, "rue", 3)) {
        c += 3;
        *o = [NSNumber numberWithBool:YES];
        return YES;
    }
    [self addErrorWithCode:EPARSE description:@"Expected 'true'"];
    return NO;
}

- (BOOL)scanRestOfFalse:(NSNumber **)o
{
    if (!strncmp(c, "alse", 4)) {
        c += 4;
        *o = [NSNumber numberWithBool:NO];
        return YES;
    }
    [self addErrorWithCode:EPARSE description:@"Expected 'false'"];
    return NO;
}

- (BOOL)scanRestOfNull:(NSNull **)o
{
    if (!strncmp(c, "ull", 3)) {
        c += 3;
        *o = [NSNull null];
        return YES;
    }
    [self addErrorWithCode:EPARSE description:@"Expected 'null'"];
    return NO;
}

- (BOOL)scanRestOfArray:(NSMutableArray **)o
{
    if (maxDepth && ++depth > maxDepth) {
        [self addErrorWithCode:EDEPTH description:@"Nested too deep"];
        return NO;
    }

    *o = [NSMutableArray arrayWithCapacity:8];

    for (; *c; ) {
        id v = nil;

        skipWhitespace(c);
        if (*c == ']' && c++) {
            depth--;
            return YES;
        }

        if (![self scanValue:&v]) {
            [self addErrorWithCode:EPARSE description:@"Expected value while parsing array"];
            return NO;
        }

        [*o addObject:v];

        skipWhitespace(c);
        if (*c == ',' && c++) {
            skipWhitespace(c);
            if (*c == ']') {
                [self addErrorWithCode:ETRAILCOMMA description:@"Trailing comma disallowed in array"];
                return NO;
            }
        }
    }

    [self addErrorWithCode:EEOF description:@"End of input while parsing array"];
    return NO;
}

- (BOOL)scanRestOfDictionary:(NSMutableDictionary **)o
{
    if (maxDepth && ++depth > maxDepth) {
        [self addErrorWithCode:EDEPTH description:@"Nested too deep"];
        return NO;
    }

    *o = [NSMutableDictionary dictionaryWithCapacity:7];

    for (; *c; ) {
        id k = nil;
        id v = nil;

        skipWhitespace(c);
        if (*c == '}' && c++) {
            depth--;
            return YES;
        }

        if (!(*c == '\"' && c++ && [self scanRestOfString:&k])) {
            [self addErrorWithCode:EPARSE description:@"Object key string expected"];
            return NO;
        }

        skipWhitespace(c);
        if (*c != ':') {
            [self addErrorWithCode:EPARSE description:@"Expected ':' separating key and value"];
            return NO;
        }
        c++;

        if (![self scanValue:&v]) {
            NSString *string = [NSString stringWithFormat:@"Object value expected for key: %@", k];
            [self addErrorWithCode:EPARSE description:string];
            return NO;
        }

        [*o setObject:v forKey:k];

        skipWhitespace(c);
        if (*c == ',' && c++) {
            skipWhitespace(c);
            if (*c == '}') {
                [self addErrorWithCode:ETRAILCOMMA description:@"Trailing comma disallowed in object"];
                return NO;
            }
        }
    }

    [self addErrorWithCode:EEOF description:@"End of input while parsing object"];
    return NO;
}

- (BOOL)scanRestOfString:(NSMutableString **)o
{
    *o = [NSMutableString stringWithCapacity:16];
    do {
        size_t len = strcspn(c, ctrl);
        if (len) {
            id t = [[NSString alloc] initWithBytesNoCopy:(char *)c
                                                  length:len
                                                encoding:NSUTF8StringEncoding
                                            freeWhenDone:NO];
            if (t) {
                [*o appendString:t];
                [t release];
                c += len;
            }
        }

        if (*c == '"') {
            c++;
            return YES;
        } else if (*c == '\\') {
            unichar uc = (unsigned char)*++c;
            switch (uc) {
                case '\\':
                case '/':
                case '"':
                    break;
                case 'b': uc = '\b'; break;
                case 'n': uc = '\n'; break;
                case 'r': uc = '\r'; break;
                case 't': uc = '\t'; break;
                case 'f': uc = '\f'; break;
                case 'u':
                    c++;
                    if (![self scanUnicodeChar:&uc]) {
                        [self addErrorWithCode:EUNICODE description:@"Broken unicode character"];
                        return NO;
                    }
                    c--;
                    break;
                default:
                    [self addErrorWithCode:EESCAPE
                               description:[NSString stringWithFormat:@"Illegal escape sequence '0x%x'", uc]];
                    return NO;
            }
            CFStringAppendCharacters((CFMutableStringRef)*o, &uc, 1);
            c++;
        } else if ((unsigned char)*c < 0x20) {
            [self addErrorWithCode:ECTRL
                       description:[NSString stringWithFormat:@"Unescaped control character '0x%x'", (unsigned char)*c]];
            return NO;
        } else {
            NSLog(@"should not be able to get here");
        }
    } while (*c);

    [self addErrorWithCode:EEOF description:@"Unexpected EOF while parsing string"];
    return NO;
}

- (BOOL)scanUnicodeChar:(unichar *)x
{
    unichar hi = 0;
    unichar lo = 0;

    if (![self scanHexQuad:&hi]) {
        [self addErrorWithCode:EUNICODE description:@"Missing hex quad"];
        return NO;
    }

    if (hi >= 0xd800) {
        if (hi <= 0xdbff) {
            if (!(*c == '\\' && ++c && *c == 'u' && ++c && [self scanHexQuad:&lo])) {
                [self addErrorWithCode:EUNICODE description:@"Missing low character in surrogate pair"];
                return NO;
            }

            if (lo < 0xdc00 || lo >= 0xdfff) {
                [self addErrorWithCode:EUNICODE description:@"Invalid low surrogate char"];
                return NO;
            }

            hi = (unichar)(((hi - 0xd800) << 10) + (lo - 0xdc00) + 0x10000);
        } else if (hi <= 0xdfff) {
            [self addErrorWithCode:EUNICODE description:@"Invalid high character in surrogate pair"];
            return NO;
        }
    }

    *x = hi;
    return YES;
}

- (BOOL)scanHexQuad:(unichar *)x
{
    *x = 0;
    for (int i = 0; i < 4; i++) {
        unichar uc = (unsigned char)*c;
        c++;
        int d = (uc >= '0' && uc <= '9') ? (uc - '0') :
                (uc >= 'a' && uc <= 'f') ? (uc - 'a' + 10) :
                (uc >= 'A' && uc <= 'F') ? (uc - 'A' + 10) : -1;
        if (d == -1) {
            [self addErrorWithCode:EUNICODE description:@"Missing hex digit in quad"];
            return NO;
        }
        *x = (unichar)(*x * 16 + d);
    }
    return YES;
}

- (BOOL)scanNumber:(NSNumber **)o
{
    const char *ns = c;

    if ('-' == *c) {
        c++;
    }

    if ('0' == *c && c++) {
        if (isdigit((unsigned char)*c)) {
            [self addErrorWithCode:EPARSENUM description:@"Leading 0 disallowed in number"];
            return NO;
        }
    } else if (!isdigit((unsigned char)*c) && c != ns) {
        [self addErrorWithCode:EPARSENUM description:@"No digits after initial minus"];
        return NO;
    } else {
        skipDigits(c);
    }

    if ('.' == *c && c++) {
        if (!isdigit((unsigned char)*c)) {
            [self addErrorWithCode:EPARSENUM description:@"No digits after decimal point"];
            return NO;
        }
        skipDigits(c);
    }

    if ('e' == *c || 'E' == *c) {
        c++;
        if ('-' == *c || '+' == *c) {
            c++;
        }
        if (!isdigit((unsigned char)*c)) {
            [self addErrorWithCode:EPARSENUM description:@"No digits after exponent"];
            return NO;
        }
        skipDigits(c);
    }

    id str = [[NSString alloc] initWithBytesNoCopy:(char *)ns
                                            length:(NSUInteger)(c - ns)
                                          encoding:NSUTF8StringEncoding
                                      freeWhenDone:NO];
    [str autorelease];
    if (str && (*o = [NSDecimalNumber decimalNumberWithString:str])) {
        return YES;
    }

    [self addErrorWithCode:EPARSENUM description:@"Failed creating decimal instance"];
    return NO;
}

- (BOOL)scanIsAtEnd
{
    skipWhitespace(c);
    return !*c;
}

@end
