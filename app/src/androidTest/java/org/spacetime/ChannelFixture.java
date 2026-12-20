package org.spacetime;

import android.content.Context;
import java.io.*;
import java.net.*;
import java.security.cert.Certificate;
import javax.net.ssl.HttpsURLConnection;

/** Instrumentation process only. Replay the two channel responses from app-private fixtures.
 *  This tests the actual package checks and Android approval flow, not TLS or connectivity. */
final class ChannelFixture extends HttpsURLConnection {
    private final File body;

    static void enable(Context app) {
        File folder = new File(app.getFilesDir(), "channel");
        URL.setURLStreamHandlerFactory(protocol -> {
            if (!"https".equals(protocol)) return null;
            return new URLStreamHandler() {
                @Override protected URLConnection openConnection(URL url) throws IOException {
                    String root = "https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/";
                    for (String name : new String[]{"version.txt", "Spacetime.apk"}) {
                        if (url.toString().equals(root + name))
                            return new ChannelFixture(url, new File(folder, name));
                    }
                    throw new IOException("Unexpected URL in fixture");
                }
            };
        });
    }

    private ChannelFixture(URL url, File body) { super(url); this.body = body; }
    @Override public int getResponseCode() { return body.isFile() ? 200 : 404; }
    @Override public InputStream getInputStream() throws IOException { return new FileInputStream(body); }
    @Override public void connect() {}
    @Override public void disconnect() {}
    @Override public boolean usingProxy() { return false; }
    @Override public String getCipherSuite() { throw new UnsupportedOperationException(); }
    @Override public Certificate[] getLocalCertificates() { throw new UnsupportedOperationException(); }
    @Override public Certificate[] getServerCertificates() { throw new UnsupportedOperationException(); }
}
