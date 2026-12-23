/* Direct.java: Android phones that share no network reach each other by Wi-Fi all the same, with Wi-Fi Direct.
 *
 * The host's phone makes a small network and the others come into it; from then on the game's ordinary sockets
 * (host_posix.c) reach everybody in it. The network has a name and a password of its own, which the host tells a guest
 * that has come by Bluetooth and asks for them (NetSession.c, PK_WANT): nobody has to look for it, choose or type, and of
 * several hosts close by each has its own guests. It is made when the first one asks.
 *
 * A phone that cannot use Bluetooth, because it is off or not allowed, can neither ask nor tell. Such phones use one
 * name and password that are the same in every copy of the game; of two such hosts close by a phone finds one.
 * (An iPhone cannot come in by itself: it plays with Android by Bluetooth.)
 *
 * Every two seconds it is looked at how things stand. All of it is on the main thread, but for what the game asks. */
package com.strutb.ridgeracer;

import android.annotation.SuppressLint;
import android.content.Context;
import android.content.pm.PackageManager;
import android.net.wifi.WifiManager;
import android.net.wifi.p2p.WifiP2pConfig;
import android.net.wifi.p2p.WifiP2pGroup;
import android.net.wifi.p2p.WifiP2pManager;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;

@SuppressLint("MissingPermission")              /* look() begins with it */
final class Direct {
    private static final int OFF = 0, HOST = 1, SEARCH = 2, KEEP = 3;           /* host.h */
    private static final String OURS = "DIRECT-RR-";            /* (it has to begin with DIRECT- and two characters) */
    private static final String NAME = OURS + "RACING", PASSWORD = "RIDGERACING";       /* without Bluetooth */
    private static final int LOOK_MS = 2000;
    private static final int TRY_MS = 15000;                    /* one attempt is given so long */
    private static final int WITHOUT_MS = 10000;                /* Bluetooth has so long to be turned on */
    private static final int INVITED_MS = 5000;                 /* the host's answer comes each second */
    private static final int LINGER_MS = 300;

    private static final Handler main = new Handler(Looper.getMainLooper());
    private static final Runnable look = Direct::look;
    private static volatile Context app;
    private static WifiP2pManager manager;
    private static WifiP2pManager.Channel channel;
    private static int mode;
    private static String name, password;                       /* of the network to be in, or null */
    private static boolean entered;                             /* asked to be in it, or in it */
    private static boolean asked;                               /* the host's: a guest wants it */
    private static long began, tried, invited;
    private static int tries;
    private static volatile byte[] open;                        /* the host's: its network is there: name\npassword */

    private Direct() {
    }

    /* ---- called from the game's thread ---- */
    /* whether this phone could come into a network */
    static boolean possible() {
        Context c = app;
        WifiManager wifi = c != null ? c.getSystemService(WifiManager.class) : null;
        return wifi != null && wifi.isWifiEnabled() && c.getPackageManager().hasSystemFeature(PackageManager.FEATURE_WIFI_DIRECT)
            && Near.has(Near.forDirect());
    }

    /* the host's: what a guest needs to come in, or null: not yet */
    static byte[] invite() {
        byte[] b = open;
        if (b == null)
            main.post(() -> {
                if (mode == HOST && !asked) {
                    asked = true;
                    lookNow();
                }
            });
        return b;
    }

    /* a guest's: the same from its host */
    static void invited(byte[] b) {
        String[] s = new String(b, StandardCharsets.UTF_8).split("\n", -1);
        if (s.length != 2 || !s[0].startsWith(OURS) || s[0].length() > 32 || s[1].length() < 8 || s[1].length() > 63)
            return;
        main.post(() -> {
            if (mode != SEARCH)
                return;
            invited = SystemClock.elapsedRealtime();
            if (s[0].equals(name) && s[1].equals(password))
                return;
            leave();
            wants(s[0], s[1]);
            lookNow();
        });
    }

    /* ---- the main thread ---- */
    static void set(Context context, int to) {
        app = context;
        if (to == mode || !app.getPackageManager().hasSystemFeature(PackageManager.FEATURE_WIFI_DIRECT))
            return;
        if (to == HOST && mode != OFF || mode == HOST && to != OFF)
            leave();                                            /* the other side of it */
        if (mode == OFF || mode == HOST || to == HOST) {
            wants(null, null);
            asked = false;
            began = SystemClock.elapsedRealtime();
        }
        mode = to;
        open = null;
        main.removeCallbacks(look);
        main.postDelayed(look, to == OFF ? LINGER_MS : 0);
    }

    /* something is different: the player has allowed it, perhaps */
    static void lookNow() {
        if (mode == HOST || mode == SEARCH) {
            main.removeCallbacks(look);
            main.post(look);
        }
    }

    private static void wants(String theName, String thePassword) {
        name = theName;
        password = thePassword;
        tries = 0;
        invited = SystemClock.elapsedRealtime();
    }

    private static String letters(int n) {
        String from = "abcdefghjkmnpqrstuvwxyz23456789";
        SecureRandom random = new SecureRandom();
        StringBuilder s = new StringBuilder();
        while (s.length() < n)
            s.append(from.charAt(random.nextInt(from.length())));
        return s.toString();
    }

    private static void look() {
        if (mode == OFF) {
            leave();
            return;
        }
        if (mode != KEEP)
            main.postDelayed(look, LOOK_MS);
        if (!possible()) {
            entered = false;
            open = null;
            return;
        }
        if (name == null && mode == HOST && asked)
            wants(OURS + letters(8), letters(16));
        else if (name == null && mode != KEEP && !Near.works() && SystemClock.elapsedRealtime() - began > WITHOUT_MS)
            wants(NAME, PASSWORD);
        if (name == null)
            return;
        if (channel == null) {
            manager = app.getSystemService(WifiP2pManager.class);
            channel = manager != null ? manager.initialize(app, main.getLooper(), () -> {
                channel = null;                                 /* the system has let go of it */
                entered = false;
                open = null;
            }) : null;
            if (channel == null)
                return;
        }
        manager.requestGroupInfo(channel, Direct::stands);
    }

    /* group: the one this phone is in, or null */
    private static void stands(WifiP2pGroup group) {
        long now = SystemClock.elapsedRealtime();
        if (mode == OFF || channel == null || name == null)
            return;
        if (group != null) {
            String is = group.getNetworkName();
            if (is == null || !is.startsWith(OURS))
                return;                                         /* another app's, a printer's: that is left alone */
            entered = true;
            if (mode == KEEP)
                return;
            if (!is.equals(name) || group.isGroupOwner() != (mode == HOST))
                leave();                                        /* left over from a game before */
            else if (mode == HOST && open == null)
                open = (name + "\n" + password).getBytes(StandardCharsets.UTF_8);
            return;
        }
        open = null;
        if (mode == KEEP) {                                     /* not in it by now: no more of the radio's time for it */
            leave();
            return;
        }
        if (mode == SEARCH && !name.equals(NAME) && now - invited > INVITED_MS) {
            leave();                                            /* that host is gone, or is reached in another way */
            wants(null, null);
            return;
        }
        if (entered && now - tried < TRY_MS)
            return;
        leave();
        entered = true;
        tried = now;
        enter(++tries);
    }

    private static void enter(int attempt) {
        WifiP2pConfig.Builder config = new WifiP2pConfig.Builder().setNetworkName(name).setPassphrase(password);
        WifiP2pManager.ActionListener answer = new WifiP2pManager.ActionListener() {
            @Override
            public void onSuccess() {
            }

            @Override
            public void onFailure(int reason) {
                Log.w("ridgeracer", "direct: no network, reason " + reason);
                if (attempt == tries)
                    tried = 0;                                  /* at the next look */
            }
        };
        if (mode == HOST) {                                     /* (Bluetooth has the other band; not all have this one) */
            config.setGroupOperatingBand(attempt % 2 == 1 ? WifiP2pConfig.GROUP_OWNER_BAND_5GHZ
                                                          : WifiP2pConfig.GROUP_OWNER_BAND_AUTO);
            manager.createGroup(channel, config.build(), answer);
        } else {
            manager.connect(channel, config.build(), answer);
        }
    }

    private static void leave() {
        if (entered && channel != null) {
            manager.cancelConnect(channel, null);
            manager.removeGroup(channel, null);
        }
        entered = false;
        open = null;
    }
}
