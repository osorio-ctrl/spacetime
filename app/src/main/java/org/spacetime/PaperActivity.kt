package org.spacetime

import android.annotation.SuppressLint
import android.app.Activity
import android.os.Bundle
import android.view.WindowManager
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebView
import android.webkit.WebViewClient
import java.io.ByteArrayInputStream

/** A private local document. Opening it pauses the Vulkan Activity and its frame loop. */
class PaperActivity : Activity() {
    private lateinit var paper: WebView

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        paper = WebView(this)
        paper.tag = "paper-stage"
        paper.settings.apply {
            allowContentAccess = false
            allowFileAccess = false
            blockNetworkLoads = true
            javaScriptEnabled = true
        }
        val files = mapOf(
            "index.html" to "text/html", "escena.js" to "application/javascript",
            "avenida.png" to "image/png", "duelo.png" to "image/png", "modelos.png" to "image/png"
        )
        val origin = "https://papel.invalid/"
        paper.webViewClient = object : WebViewClient() {
            override fun shouldOverrideUrlLoading(view: WebView, request: WebResourceRequest): Boolean {
                if (request.isForMainFrame && request.url.toString() == origin + "salir") finish()
                return true
            }

            override fun shouldInterceptRequest(view: WebView, request: WebResourceRequest): WebResourceResponse {
                val file = request.url.toString().removePrefix(origin)
                val mime = files[file]
                if (mime == null) {
                    return WebResourceResponse("text/plain", "utf-8", 404, "Not found",
                        emptyMap(), ByteArrayInputStream(byteArrayOf()))
                }
                val encoding = if (mime.startsWith("image/")) null else "utf-8"
                return WebResourceResponse(mime, encoding, assets.open("papel/$file"))
            }
        }
        setContentView(paper)
        paper.loadUrl(origin + "index.html")
    }

    override fun onDestroy() {
        (paper.parent as? android.view.ViewGroup)?.removeView(paper)
        paper.destroy()
        super.onDestroy()
    }
}
