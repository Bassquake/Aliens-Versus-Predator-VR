package com.bassquake.avpvr

import android.content.Context
import android.content.Intent
import android.content.ServiceConnection
import android.net.wifi.WifiManager
import android.os.Bundle
import org.libsdl.app.SDLActivity

class MainActivity : SDLActivity() {

    // Held so the Wi-Fi stack delivers incoming broadcast/multicast UDP, which
    // Android otherwise drops. Needed for LAN multiplayer host discovery.
    private var multicastLock: WifiManager.MulticastLock? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        try {
            val wifi = applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
            multicastLock = wifi.createMulticastLock("avpvr-discovery").apply {
                setReferenceCounted(false)
                acquire()
            }
        } catch (e: Exception) {
            android.util.Log.w("AvP", "multicast lock unavailable: ${e.message}")
        }
    }

    // ---- In-game update (source/src/updatecheck.c) ---------------------------
    // Called from the game's update thread through JNI, so these are public,
    // take simple types and hop to the UI thread for anything that starts an
    // activity. The APK is downloaded by the game; these only hand it over.

    /** True once the player has allowed this app to install apps. */
    fun updateCanInstall(): Boolean = try {
        packageManager.canRequestPackageInstalls()
    } catch (e: Exception) { false }

    /** Opens this app's "Install unknown apps" page (one-off, per device). */
    fun updateRequestPermission() {
        runOnUiThread {
            try {
                startActivity(Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    android.net.Uri.parse("package:$packageName")))
            } catch (e: Exception) {
                android.util.Log.e("AvP", "UPDATE: cannot open install permission page: $e")
            }
        }
    }

    /** Hands a downloaded APK to the system installer. The player confirms there. */
    fun updateInstallApk(path: String): Boolean {
        return try {
            val uri = androidx.core.content.FileProvider.getUriForFile(
                this, "$packageName.updates", java.io.File(path))
            runOnUiThread {
                val intent = Intent(Intent.ACTION_VIEW).apply {
                    setDataAndType(uri, "application/vnd.android.package-archive")
                    addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
                    // Straight to the system installer: with SideQuest or a file manager
                    // installed, Horizon OS otherwise shows an "Open with" chooser.
                    setPackage("com.android.packageinstaller")
                }
                try {
                    startActivity(intent)
                } catch (e: android.content.ActivityNotFoundException) {
                    // A device whose installer has another package name: let it choose.
                    intent.setPackage(null)
                    startActivity(intent)
                }
            }
            true
        } catch (e: Exception) {
            android.util.Log.e("AvP", "UPDATE: cannot start installer: $e")
            false
        }
    }

    override fun onDestroy() {
        try { multicastLock?.release() } catch (e: Exception) { }
        multicastLock = null
        super.onDestroy()
    }

    override fun getLibraries(): Array<String> {
        return arrayOf(
            "openxr_loader",
            "SDL3",
            "avpvr"
        )
    }

    override fun getMainSharedObject(): String {
        return "libavpvr.so"
    }

    override fun getMainFunction(): String {
        return "SDL_main"
    }

    // The Meta Quest OS automatically binds OVRMetricsToolClient using the Activity context.
    // Redirect all bindService calls to applicationContext so connections are tied to the
    // process lifetime rather than the Activity — prevents the ServiceConnectionLeaked warning.
    override fun bindService(service: Intent, conn: ServiceConnection, flags: Int): Boolean {
        return applicationContext.bindService(service, conn, flags)
    }

    // The matching unbind MUST go through the same context the bind used, otherwise the
    // Activity's LoadedApk has no record of the connection and unbindService() throws
    // "IllegalArgumentException: Service not registered". On exit the runtime's
    // OVRMetricsToolClient.shutdown() unbinds on this Activity context, which previously
    // crashed the process ("Aliens Versus Predator has stopped"). Redirect to
    // applicationContext to match bindService above, and swallow the benign case where the
    // connection was never registered / already unbound.
    override fun unbindService(conn: ServiceConnection) {
        try {
            applicationContext.unbindService(conn)
        } catch (e: IllegalArgumentException) {
            android.util.Log.w("AvP", "unbindService ignored (not registered): ${e.message}")
        }
    }

    companion object {
        // Used to load the 'avp' library on application startup.
        init {
            try {
                System.loadLibrary("openxr_loader")
                System.loadLibrary("SDL3")
                System.loadLibrary("avpvr")
                android.util.Log.i("SDL_CHECK", "SUCCESS: SDL3 library loaded!")
            } catch (e: UnsatisfiedLinkError) {
                android.util.Log.e("SDL_CHECK", "FAILURE: Could not load native library: ${e.message}")
            }
        }
    }
}
