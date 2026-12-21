package org.spacetime

import android.app.Activity
import android.content.res.AssetManager
import android.os.*
import android.util.Log
import android.view.*
import android.widget.FrameLayout

class MainActivity : Activity(), SurfaceHolder.Callback, Choreographer.FrameCallback {
    private external fun create(assets: AssetManager): Long
    private external fun attach(handle: Long, surface: Surface?)
    private external fun input(handle: Long, action: Int, x: Float, y: Float)
    private external fun tick(handle: Long, heat: Int): Int
    private external fun destroy(handle: Long)

    private val worker = HandlerThread("Vulkan")
    private lateinit var render: Handler
    private lateinit var power: PowerManager
    private var engine = 0L
    private lateinit var pad: StreetPad
    private lateinit var corners: Array<View>
    private var status = 0
    private var playing = false
    private var ready = false
    private var lastFrame = 0L
    @Volatile private var heat = 0
    private var output: Surface? = null
    private var nightVision = false
    private var menu: SceneMenu? = null

    private fun send(action: Int, x: Float, y: Float) {
        render.post { if (engine != 0L) input(engine, action, x, y) }
    }
    private val thermal = PowerManager.OnThermalStatusChangedListener {
        heat = it
        requestRate()
    }
    private fun requestRate() {
        if (Build.VERSION.SDK_INT >= 30) {
            val hz = when {
                heat >= 3 -> 30f
                heat >= 2 -> 60f
                else -> display?.supportedModes?.maxOfOrNull { it.refreshRate }?.coerceAtMost(120f) ?: 60f
            }
            output?.takeIf { it.isValid }?.setFrameRate(hz, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT)
        }
    }

    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        power = getSystemService(PowerManager::class.java)
        power.addThermalStatusListener(thermal)
        worker.start()
        render = Handler(worker.looper)
        val initialNightVision = state?.getBoolean("nightVision") ?: false
        nightVision = initialNightVision
        render.post {
            System.loadLibrary("spacetime")
            engine = create(assets)
            if (initialNightVision && engine != 0L) input(engine, 13, 1f, 0f)
        }
        val space = SurfaceView(this)
        space.holder.addCallback(this)
        space.setOnTouchListener(Navigation(space, ::send))
        val night = NightVisionButton(this, initialNightVision)
        night.setOnClickListener {
            nightVision = night.isChecked()
            send(13, if (nightVision) 1f else 0f, 0f)
        }
        val openMenu = SceneMenuButton(this)
        corners = arrayOf(openMenu, night)
        pad = StreetPad(this, ::send)
        val simulation = FrameLayout(this).apply {
            // All contacts in an ongoing navigation gesture stay with its first target.
            isMotionEventSplittingEnabled = false
            addView(space)
            addView(pad)
            addView(night)
            addView(openMenu)
        }
        val root = FrameLayout(this)
        root.addView(simulation)
        setContentView(root)
        openMenu.setOnClickListener {
            pad.stop()
            if (menu == null) {
                val dialog = SceneMenu(this, ::send) {
                    menu?.let { root.removeView(it) }
                    menu = null
                    simulation.importantForAccessibility = View.IMPORTANT_FOR_ACCESSIBILITY_AUTO
                    simulation.descendantFocusability = FrameLayout.FOCUS_AFTER_DESCENDANTS
                    immersive()
                }
                menu = dialog
                simulation.importantForAccessibility = View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS
                simulation.descendantFocusability = FrameLayout.FOCUS_BLOCK_DESCENDANTS
                root.addView(dialog)
            }
        }
        // Android 11 requires the decor view before querying the window insets controller.
        immersive()
    }
    @Suppress("DEPRECATION")
    private fun immersive() {
        if (Build.VERSION.SDK_INT >= 30) {
            window.setDecorFitsSystemWindows(false)
            window.insetsController?.apply {
                systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
                hide(WindowInsets.Type.systemBars())
            }
        } else window.decorView.systemUiVisibility = 5894
    }
    override fun onSaveInstanceState(outState: Bundle) {
        outState.putBoolean("nightVision", nightVision)
        super.onSaveInstanceState(outState)
    }
    @Suppress("DEPRECATION", "OVERRIDE_DEPRECATION")
    override fun onBackPressed() {
        val current = menu
        if (current != null) current.dismiss() else super.onBackPressed()
    }
    override fun onWindowFocusChanged(focus: Boolean) {
        super.onWindowFocusChanged(focus)
        if (focus) immersive() else pad.stop()
    }
    override fun surfaceCreated(holder: SurfaceHolder) = Unit
    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        val surface = holder.surface
        output = surface
        requestRate()
        render.post {
            ready = false
            if (surface.isValid && engine != 0L) {
                try {
                    attach(engine, surface)
                    ready = true
                } catch (error: IllegalStateException) {
                    Log.e("Spacetime", "Surface", error)
                }
            }
        }
    }
    override fun surfaceDestroyed(holder: SurfaceHolder) {
        output = null
        render.post {
            ready = false
            if (engine != 0L) attach(engine, null)
        }
    }
    override fun onResume() {
        super.onResume()
        Updates.checkNow(this)
        render.post {
            playing = true
            Choreographer.getInstance().postFrameCallback(this)
        }
    }
    override fun onPause() {
        pad.stop()
        render.post {
            playing = false
            Choreographer.getInstance().removeFrameCallback(this)
        }
        super.onPause()
    }
    override fun onDestroy() {
        power.removeThermalStatusListener(thermal)
        render.post {
            destroy(engine)
            engine = 0
            worker.quitSafely()
        }
        super.onDestroy()
    }
    override fun doFrame(frameTimeNanos: Long) {
        if (!playing) return
        val thermalLimit = when {
            heat >= 4 -> 64_000_000L
            heat >= 3 -> 31_000_000L
            else -> 0L
        }
        if (ready && frameTimeNanos - lastFrame >= thermalLimit) {
            try {
                val next = tick(engine, heat)
                if (next != status) {
                    status = next
                    runOnUiThread {
                        pad.display(next)
                        val edge = if (next == 0) Gravity.BOTTOM else Gravity.TOP
                        for (button in corners) {
                            val lp = button.layoutParams as FrameLayout.LayoutParams
                            if ((lp.gravity and Gravity.VERTICAL_GRAVITY_MASK) != edge) {
                                lp.gravity = (lp.gravity and Gravity.VERTICAL_GRAVITY_MASK.inv()) or edge
                                button.layoutParams = lp
                            }
                        }
                        (pad.parent as? FrameLayout)?.isMotionEventSplittingEnabled = next != 0
                    }
                }
                lastFrame = frameTimeNanos
            } catch (error: IllegalStateException) {
                ready = false
                Log.e("Spacetime", "Vulkan", error)
            }
        }
        Choreographer.getInstance().postFrameCallback(this)
    }
}
