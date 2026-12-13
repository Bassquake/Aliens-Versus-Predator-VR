/* "Check For Updates": asks GitHub once per launch for the newest release and, if it
 * is newer than this build, the main menu shows one line saying so (avp_menus.c,
 * RenderHelpString).
 *
 * Source of truth: the tag of the latest published release,
 *   https://api.github.com/repos/Bassquake/Aliens-Versus-Predator-VR/releases/latest
 * (drafts and pre-releases are excluded by GitHub). Publishing a release IS the alert;
 * nothing else has to be updated. Tags are compared numerically with
 * AVP_VERSION_STRING, a leading "v" ignored, so "1.5", "v1.5" and "1.4.1" all work.
 *
 * One background thread, started at launch, never waited for: no network, a slow
 * network or any parse failure simply means no line. Each platform uses what it
 * already has, so nothing new is bundled:
 *   Windows        WinHTTP (part of Windows)
 *   Android        java.net.HttpURLConnection through JNI (SDL attaches its threads)
 *   Linux / macOS  the system curl command
 *
 * Off switch: "Check For Updates" in Extra Cheats (UpdateCheckOff), stored in
 * config.cfg as "#CHECKUPDATES 0" (main.c), because the check runs before any
 * profile is loaded. Off also hides a result already fetched. */

/* popen/pclose are POSIX, not C: glibc hides them without a feature macro. Must
   come before ANY include (main.c learned this with dladdr). */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "avp_version.h"

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#endif

#ifdef __ANDROID__
#include <jni.h>
#endif

#define UPDATE_HOST "api.github.com"
#define UPDATE_PATH "/repos/Bassquake/Aliens-Versus-Predator-VR/releases/latest"
#define UPDATE_URL  "https://" UPDATE_HOST UPDATE_PATH
#define UPDATE_TIMEOUT_MS 10000
/* tag_name sits near the top of the reply, so the rest (the release notes, the asset
   list) can be cut off unread. */
#define UPDATE_MAX_REPLY  (64 * 1024)

int UpdateCheckOff = 0;   /* Extra Cheats "Check For Updates": 0 = On (default), 1 = Off */

static SDL_AtomicInt s_state;   /* 0 = not started, 1 = running, 2 = done */
static char s_newVersion[32];   /* written before s_state becomes 2, read only after */

/* ---- fetch: fills buf (NUL-terminated), returns bytes read or -1 ---------------- */

#if defined(_WIN32)
static int Fetch(char *buf, int cap)
{
    HINTERNET hs = NULL, hc = NULL, hr = NULL;
    DWORD status = 0, len = sizeof status, got = 0;
    int total = -1;

    hs = WinHttpOpen(L"AvP-VR-UpdateCheck", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hs) goto done;
    WinHttpSetTimeouts(hs, UPDATE_TIMEOUT_MS, UPDATE_TIMEOUT_MS, UPDATE_TIMEOUT_MS, UPDATE_TIMEOUT_MS);
    hc = WinHttpConnect(hs, L"" UPDATE_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hc) goto done;
    hr = WinHttpOpenRequest(hc, L"GET", L"" UPDATE_PATH, NULL, WINHTTP_NO_REFERER,
                            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hr) goto done;
    if (!WinHttpSendRequest(hr, L"Accept: application/vnd.github+json\r\n", (DWORD)-1L,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) goto done;
    if (!WinHttpReceiveResponse(hr, NULL)) goto done;
    if (!WinHttpQueryHeaders(hr, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX)
        || status != 200) goto done;

    total = 0;
    while (total < cap - 1) {
        if (!WinHttpReadData(hr, buf + total, (DWORD)(cap - 1 - total), &got) || got == 0) break;
        total += (int)got;
    }
    buf[total] = '\0';

done:
    if (hr) WinHttpCloseHandle(hr);
    if (hc) WinHttpCloseHandle(hc);
    if (hs) WinHttpCloseHandle(hs);
    return total;
}

#elif defined(__ANDROID__)
/* Everything used here is a SYSTEM class: FindClass on a thread other than main
   only sees the system class loader, so an app class (MainActivity) would not be
   found from here. */
static int JniFailed(JNIEnv *env)
{
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return 1; }
    return 0;
}

static int Fetch(char *buf, int cap)
{
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    int total = -1;
    jclass urlCls, connCls, scanCls;
    jobject url = NULL, conn = NULL, in = NULL, scan = NULL;
    jstring jurl, jtext = NULL;

    if (!env) return -1;
    if ((*env)->PushLocalFrame(env, 32) < 0) { JniFailed(env); return -1; }

    urlCls  = (*env)->FindClass(env, "java/net/URL");
    connCls = (*env)->FindClass(env, "java/net/HttpURLConnection");
    scanCls = (*env)->FindClass(env, "java/util/Scanner");
    if (JniFailed(env) || !urlCls || !connCls || !scanCls) goto done;

    jurl = (*env)->NewStringUTF(env, UPDATE_URL);
    url  = (*env)->NewObject(env, urlCls,
               (*env)->GetMethodID(env, urlCls, "<init>", "(Ljava/lang/String;)V"), jurl);
    if (JniFailed(env) || !url) goto done;
    conn = (*env)->CallObjectMethod(env, url,
               (*env)->GetMethodID(env, urlCls, "openConnection", "()Ljava/net/URLConnection;"));
    if (JniFailed(env) || !conn) goto done;

    (*env)->CallVoidMethod(env, conn, (*env)->GetMethodID(env, connCls, "setConnectTimeout", "(I)V"), UPDATE_TIMEOUT_MS);
    (*env)->CallVoidMethod(env, conn, (*env)->GetMethodID(env, connCls, "setReadTimeout", "(I)V"), UPDATE_TIMEOUT_MS);
    (*env)->CallVoidMethod(env, conn,
        (*env)->GetMethodID(env, connCls, "setRequestProperty", "(Ljava/lang/String;Ljava/lang/String;)V"),
        (*env)->NewStringUTF(env, "Accept"), (*env)->NewStringUTF(env, "application/vnd.github+json"));
    if (JniFailed(env)) goto disconnect;

    if ((*env)->CallIntMethod(env, conn,
            (*env)->GetMethodID(env, connCls, "getResponseCode", "()I")) != 200
        || JniFailed(env)) goto disconnect;

    in = (*env)->CallObjectMethod(env, conn,
             (*env)->GetMethodID(env, connCls, "getInputStream", "()Ljava/io/InputStream;"));
    if (JniFailed(env) || !in) goto disconnect;

    /* new Scanner(in, "UTF-8").useDelimiter("\\A").next() reads the whole stream. */
    scan = (*env)->NewObject(env, scanCls,
               (*env)->GetMethodID(env, scanCls, "<init>", "(Ljava/io/InputStream;Ljava/lang/String;)V"),
               in, (*env)->NewStringUTF(env, "UTF-8"));
    if (JniFailed(env) || !scan) goto disconnect;
    scan = (*env)->CallObjectMethod(env, scan,
               (*env)->GetMethodID(env, scanCls, "useDelimiter", "(Ljava/lang/String;)Ljava/util/Scanner;"),
               (*env)->NewStringUTF(env, "\\A"));
    if (JniFailed(env) || !scan) goto disconnect;
    jtext = (jstring)(*env)->CallObjectMethod(env, scan,
               (*env)->GetMethodID(env, scanCls, "next", "()Ljava/lang/String;"));
    if (JniFailed(env) || !jtext) goto disconnect;

    {
        const char *s = (*env)->GetStringUTFChars(env, jtext, NULL);
        if (s) {
            SDL_strlcpy(buf, s, (size_t)cap);
            total = (int)SDL_strlen(buf);
            (*env)->ReleaseStringUTFChars(env, jtext, s);
        }
    }

disconnect:
    (*env)->CallVoidMethod(env, conn, (*env)->GetMethodID(env, connCls, "disconnect", "()V"));
    JniFailed(env);
done:
    (*env)->PopLocalFrame(env, NULL);
    return total;
}

#else
static int Fetch(char *buf, int cap)
{
    /* No libcurl to link against, but the curl command is standard on macOS and on
       nearly every Linux desktop. Missing curl just produces no output. */
    FILE *p = popen("curl -fsSL --max-time 10 -H 'Accept: application/vnd.github+json' "
                    "'" UPDATE_URL "' 2>/dev/null", "r");
    int total = 0;
    size_t n;

    if (!p) return -1;
    while (total < cap - 1 && (n = fread(buf + total, 1, (size_t)(cap - 1 - total), p)) > 0)
        total += (int)n;
    buf[total] = '\0';
    pclose(p);
    return total > 0 ? total : -1;
}
#endif

/* ---- version handling ------------------------------------------------------------ */

/* "v1.4.1" -> {1,4,1,0}. Stops at the first character that is neither a digit nor
   a dot, so "1.5-hotfix" is 1.5. */
static void ParseVersion(const char *s, int out[4])
{
    int i = 0;
    out[0] = out[1] = out[2] = out[3] = 0;
    while (*s == 'v' || *s == 'V' || *s == ' ') s++;
    while (i < 4 && *s >= '0' && *s <= '9') {
        out[i] = 0;
        while (*s >= '0' && *s <= '9') out[i] = out[i] * 10 + (*s++ - '0');
        i++;
        if (*s != '.') break;
        s++;
    }
}

static int VersionNewer(const char *remote, const char *local)
{
    int r[4], l[4], i;
    ParseVersion(remote, r);
    ParseVersion(local, l);
    for (i = 0; i < 4; i++)
        if (r[i] != l[i]) return r[i] > l[i];
    return 0;
}

/* The value of "tag_name" in the reply, or 0. */
static int FindTag(const char *json, char *out, int cap)
{
    const char *p = strstr(json, "\"tag_name\"");
    int n = 0;
    if (!p) return 0;
    p += 10;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p++ != ':') return 0;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p++ != '"') return 0;
    while (*p && *p != '"' && n < cap - 1) out[n++] = *p++;
    out[n] = '\0';
    return (*p == '"' && n > 0);
}

static int SDLCALL UpdateCheckThread(void *unused)
{
    char *reply = (char *)SDL_malloc(UPDATE_MAX_REPLY);
    char tag[32];
    /* AVP_UPDATE_LOCAL pretends this build is another version, for testing the line. */
    const char *local = SDL_getenv("AVP_UPDATE_LOCAL");
    (void)unused;
    if (!local || !*local) local = AVP_VERSION_STRING;

    if (reply && Fetch(reply, UPDATE_MAX_REPLY) > 0 && FindTag(reply, tag, sizeof tag)) {
        if (VersionNewer(tag, local)) {
            const char *t = tag;
            while (*t == 'v' || *t == 'V') t++;
            SDL_strlcpy(s_newVersion, t, sizeof s_newVersion);
            SDL_Log("UPDATE: %s is available (this build is %s)", s_newVersion, local);
        } else {
            SDL_Log("UPDATE: up to date (latest release %s, this build %s)", tag, local);
        }
    } else {
        SDL_Log("UPDATE: could not check for updates");
    }
    SDL_free(reply);
    SDL_SetAtomicInt(&s_state, 2);
    return 0;
}

/* Start the check, once per run. Does nothing while the option is off; turning it
   on later (Extra Cheats) calls this again. */
void UpdateCheck_Start(void)
{
    SDL_Thread *t;
    if (UpdateCheckOff) return;
    if (!SDL_CompareAndSwapAtomicInt(&s_state, 0, 1)) return;
    t = SDL_CreateThread(UpdateCheckThread, "UpdateCheck", NULL);
    if (t) SDL_DetachThread(t);
    else   SDL_SetAtomicInt(&s_state, 2);
}

/* The newer version's number ("1.5"), or NULL if there is none, the check has not
   finished, or the option is off. */
const char *UpdateCheck_NewVersion(void)
{
    if (UpdateCheckOff) return NULL;
    if (SDL_GetAtomicInt(&s_state) != 2) return NULL;
    return s_newVersion[0] ? s_newVersion : NULL;
}
