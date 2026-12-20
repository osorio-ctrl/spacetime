package org.spacetime

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.os.Build
import android.view.Gravity
import android.view.View
import android.view.WindowInsets
import android.view.accessibility.AccessibilityNodeInfo
import android.widget.Checkable
import android.widget.FrameLayout
import kotlin.math.roundToInt

/** A 48 dp hit target around a smaller eye and crescent, drawn in vector coordinates. */
internal class NightVisionButton(context: Context, initial: Boolean) : View(context), Checkable {
    private val density = resources.displayMetrics.density
    private val brush = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        strokeJoin = Paint.Join.ROUND
        strokeCap = Paint.Cap.ROUND
    }
    private val eye = Path().apply {
        moveTo(10.5f, 24f)
        cubicTo(17.5f, 13.8f, 30.5f, 13.8f, 37.5f, 24f)
        cubicTo(30.5f, 34.2f, 17.5f, 34.2f, 10.5f, 24f)
        close()
    }
    private val crescent = Path().apply {
        moveTo(25.4f, 19.35f)
        cubicTo(21.7f, 18.1f, 17.95f, 22.4f, 19.95f, 26.1f)
        cubicTo(21.9f, 29.9f, 27.4f, 29.25f, 28.55f, 25.4f)
        cubicTo(24.9f, 26.35f, 22.55f, 22.0f, 25.4f, 19.35f)
        close()
    }
    private val glint = Path().apply {
        moveTo(27.7f, 19.9f)
        quadTo(27.95f, 21.7f, 29.45f, 21.9f)
        quadTo(27.95f, 22.1f, 27.7f, 23.9f)
        quadTo(27.45f, 22.1f, 25.95f, 21.9f)
        quadTo(27.45f, 21.7f, 27.7f, 19.9f)
        close()
    }
    private var night = initial

    init {
        tag = "night-vision"
        contentDescription = "Visión nocturna"
        isClickable = true
        isFocusable = true
        val side = (48 * density).roundToInt()
        layoutParams = FrameLayout.LayoutParams(side, side, Gravity.BOTTOM or Gravity.RIGHT)
        setOnApplyWindowInsetsListener { _, insets ->
            val safe = if (Build.VERSION.SDK_INT >= 30) {
                insets.getInsets(WindowInsets.Type.displayCutout() or
                    WindowInsets.Type.systemGestures() or WindowInsets.Type.systemBars())
            } else {
                @Suppress("DEPRECATION")
                insets.systemGestureInsets
            }
            val gutter = (10 * density).roundToInt()
            val right = gutter + maxOf(safe.right, insets.displayCutout?.safeInsetRight ?: 0)
            val bottom = gutter + maxOf(safe.bottom, insets.displayCutout?.safeInsetBottom ?: 0)
            val lp = layoutParams as FrameLayout.LayoutParams
            if (right != lp.rightMargin || bottom != lp.bottomMargin) {
                lp.rightMargin = right
                lp.bottomMargin = bottom
                layoutParams = lp
            }
            insets
        }
    }

    override fun getAccessibilityClassName(): CharSequence = "android.widget.ToggleButton"
    override fun onInitializeAccessibilityNodeInfo(info: AccessibilityNodeInfo) {
        super.onInitializeAccessibilityNodeInfo(info)
        info.isCheckable = true
        info.isChecked = night
    }
    override fun isChecked() = night
    override fun setChecked(value: Boolean) {
        if (night == value) return
        night = value
        invalidate()
    }
    override fun toggle() = setChecked(!night)
    override fun performClick(): Boolean {
        toggle()
        return super.performClick()
    }
    override fun drawableStateChanged() {
        super.drawableStateChanged()
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        canvas.save()
        canvas.scale(width / 48f, height / 48f)
        brush.style = Paint.Style.FILL
        brush.color = Color.argb(if (isPressed) 192 else 110, 5, 17, 30)
        canvas.drawCircle(24f, 24f, 19.5f, brush)
        val tint = if (night) Color.rgb(112, 232, 214) else Color.rgb(176, 200, 222)
        brush.style = Paint.Style.STROKE
        brush.strokeWidth = if (isFocused) 1.5f else .7f
        brush.color = tint
        brush.alpha = when {
            isFocused || isPressed -> 210
            night -> 95
            else -> 44
        }
        canvas.drawCircle(24f, 24f, 19.5f, brush)
        brush.alpha = if (night || isPressed) 245 else 178
        brush.strokeWidth = 1.45f
        canvas.drawPath(eye, brush)
        brush.style = Paint.Style.FILL
        canvas.drawPath(crescent, brush)
        canvas.drawPath(glint, brush)
        canvas.restore()
    }
}
