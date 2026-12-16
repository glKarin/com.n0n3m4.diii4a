#ifndef _GIT_INFO_COMPAT_H
#define _GIT_INFO_COMPAT_H

#ifdef _DIII4A //karin: ignore git

#ifdef __cplusplus
constexpr const char *GIT_DESCRIPTION = "This is 5.0.3";
constexpr const char *GIT_TAG = "7910df7";
constexpr int GIT_DISTANCE = 0;
constexpr const char *GIT_HASH = "7910df7102033fd7754a317f3254f24101135926";
constexpr const char *GIT_TIME = "Sep 24 2026";
#else
#define GIT_DESCRIPTION "This is 5.0.3"
#define GIT_TAG "7910df7"
#define GIT_DISTANCE 0
#define GIT_HASH "7910df7102033fd7754a317f3254f24101135926"
#define GIT_TIME "Sep 24 2026"
#endif

#endif

#endif
