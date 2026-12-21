package org.spacetime

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.os.Build
import android.view.Gravity
import android.view.View
import android.view.WindowInsets
import android.widget.FrameLayout
import kotlin.math.roundToInt

/** Both corner buttons share a 48 dp target and avoid the navigation gesture edges. */
internal fun View.placeCornerButton(right: Boolean) {
    val density = resources.displayMetrics.density
    val side = (48 * density).roundToInt()
    val gutter = (10 * density).roundToInt()
    val gravity = Gravity.BOTTOM or (if (right) Gravity.RIGHT else Gravity.LEFT)
    layoutParams = FrameLayout.LayoutParams(side, side, gravity).apply {
        setMargins(gutter, 0, gutter, gutter)
    }
    setOnApplyWindowInsetsListener { _, insets ->
        val safe = if (Build.VERSION.SDK_INT >= 30) {
            insets.getInsets(WindowInsets.Type.displayCutout() or
                WindowInsets.Type.systemGestures() or WindowInsets.Type.systemBars())
        } else {
            @Suppress("DEPRECATION")
            insets.systemGestureInsets
        }
        val cutout = insets.displayCutout
        val x1 = gutter + maxOf(safe.left, cutout?.safeInsetLeft ?: 0)
        val x2 = gutter + maxOf(safe.right, cutout?.safeInsetRight ?: 0)
        val y = gutter + maxOf(safe.bottom, cutout?.safeInsetBottom ?: 0)
        val top = gutter + maxOf(safe.top, cutout?.safeInsetTop ?: 0)
        val lp = layoutParams as FrameLayout.LayoutParams
        if (lp.leftMargin != x1 || lp.rightMargin != x2 || lp.bottomMargin != y || lp.topMargin != top) {
            lp.setMargins(x1, top, x2, y)
            layoutParams = lp
        }
        insets
    }
}

internal class SceneMenuButton(context: Context) : View(context) {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { strokeCap = Paint.Cap.ROUND }

    // This button lasts as long as the native engine, unlike each transient
    // menu. Indices match the studio commands, with separate wardrobes at
    // 3 and 9. The default motion is idle. Both outfits start at index zero.
    val studioSelection = IntArray(10).apply { this[4] = 1 }
    var studioScroll = 0
    var inStudio = false
        set(value) {
            field = value
            contentDescription = if (value) "Ajustar personaje" else "Abrir atlas"
        }

    init {
        tag = "scene-menu"
        contentDescription = "Abrir atlas"
        isFocusable = true
        isClickable = true
        placeCornerButton(right = false)
    }

    override fun getAccessibilityClassName(): CharSequence = "android.widget.Button"

    override fun drawableStateChanged() {
        super.drawableStateChanged()
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        canvas.save()
        canvas.scale(width / 48f, height / 48f)
        paint.style = Paint.Style.FILL
        paint.color = Color.argb(if (isPressed) 192 else 110, 5, 17, 30)
        canvas.drawCircle(24f, 24f, 19.5f, paint)
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = if (isFocused) 1.5f else .7f
        paint.color = Color.rgb(176, 200, 222)
        paint.alpha = if (isFocused || isPressed) 210 else 44
        canvas.drawCircle(24f, 24f, 19.5f, paint)
        paint.alpha = if (isPressed) 245 else 178
        paint.strokeWidth = 1.5f
        canvas.drawLine(15f, 18f, 27.5f, 18f, paint)
        canvas.drawLine(15f, 24f, 33f, 24f, paint)
        canvas.drawLine(15f, 30f, 28.5f, 30f, paint)
        paint.style = Paint.Style.FILL
        canvas.drawCircle(32f, 18f, 1.55f, paint)
        canvas.restore()
    }
}
