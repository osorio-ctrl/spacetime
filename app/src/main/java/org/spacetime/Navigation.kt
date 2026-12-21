package org.spacetime

import android.view.MotionEvent
import android.view.View
import kotlin.math.*

internal class Navigation(private val view: View, val send: (Int,Float,Float)->Unit) : View.OnTouchListener {
    private var fingers = 0
    private var maxFingers = 0
    private var startX = 0f
    private var startY = 0f
    private var x = 0f
    private var y = 0f
    private var span = 0f
    private var angle = 0f
    private var moved = false
    private var translating = false
    private var pinching = false
    private var rolling = false
    private var initialSpan = 0f
    private var initialAngle = 0f
    private var consumed = false
    private var tap = 0L
    private var tx = 0f
    private var ty = 0f
    private val hold = Runnable {
        if (fingers == 2 && !moved) {
            send(6,0f,0f)
            consumed = true
        }
    }
    override fun onTouch(v: View, e: MotionEvent): Boolean {
        val unit = v.height.coerceAtLeast(1).toFloat()
        val w = v.width.coerceAtLeast(1).toFloat()
        val n = e.pointerCount
        val cx = (0 until n).sumOf { e.getX(it).toDouble() }.toFloat()/n
        val cy = (0 until n).sumOf { e.getY(it).toDouble() }.toFloat()/n
        val sx = if (n>1) e.getX(1)-e.getX(0) else 0f
        val sy = if (n>1) e.getY(1)-e.getY(0) else 0f
        // A sensor can report coincident fingertips just before lift-off.
        // Ignore spacing below the contact width instead of taking log(0).
        val minSpan = max(1f,view.resources.displayMetrics.density*12f)
        val radius = hypot(sx,sy).coerceAtLeast(minSpan)
        val a = atan2(sy,sx)
        val threshold = min(w,unit)*.015f
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN,MotionEvent.ACTION_POINTER_DOWN -> {
                if (n==1) { consumed=false; maxFingers=0 }
                fingers=n
                maxFingers=max(n,maxFingers)
                moved=false
                translating=false
                pinching=false
                rolling=false
                initialSpan=radius
                initialAngle=a
                startX=cx
                startY=cy
                view.removeCallbacks(hold)
                if (n==2) {
                    tap=0L
                    view.postDelayed(hold,560)
                }
            }
            MotionEvent.ACTION_MOVE -> {
                if (n!=maxFingers || consumed) return true
                val dx = cx-x
                val dy = cy-y
                val twist = atan2(sin(a-angle),cos(a-angle))
                if (!moved && hypot(cx-startX,cy-startY)<threshold &&
                    abs(span-radius)<threshold && abs(twist)<.04f) return true
                if (n==2 && !moved) {
                    // Lock the two-finger interpretation until a finger lifts.
                    // An asymmetric pinch must not release an orbital anchor.
                    translating = hypot(dx,dy)>max(abs(span-radius),radius*abs(twist))*.8f
                }
                moved=true
                view.removeCallbacks(hold)
                when(n) {
                    1 -> send(1,dx/unit*1.8f,dy/unit*1.8f)
                    2 -> {
                        if (translating) send(2,dx/unit,dy/unit)
                        else {
                            // Separate pan, scale and roll. A spurious roll
                            // command, even a zero, can detach lunar tracking.
                            if (!pinching && abs(radius-initialSpan)>=threshold) pinching=true
                            if (pinching && radius!=span) {
                                val zoom=ln(radius/span).coerceIn(-.5f,.5f)*2.7f
                                send(3,zoom,0f)
                            }
                            val totalTurn=atan2(sin(a-initialAngle),cos(a-initialAngle))
                            if (radius>minSpan && span>minSpan) {
                                if (!rolling && abs(totalTurn)>.07f) rolling=true
                                if (rolling && abs(twist)>.0001f) send(4,twist,0f)
                            } else {
                                initialAngle=a
                                rolling=false
                            }
                        }
                    }
                    3 -> if (abs(cx-startX)>w*.16f && abs(cx-startX)>abs(cy-startY)) {
                        send(7,if (cx<startX) 1f else -1f,0f)
                        consumed=true
                    } else if (abs(cy-startY)>abs(cx-startX)) send(8,-dy/unit*7f,0f)
                    4 -> if (abs(cy-startY)>abs(cx-startX)) {
                        if (abs(cy-startY)>unit*.12f) {
                            send(12,if (cy<startY) 1f else -1f,0f)
                            consumed=true
                        }
                    } else send(11,dx/w*6.28f,0f)
                }
            }
            MotionEvent.ACTION_UP,MotionEvent.ACTION_POINTER_UP,MotionEvent.ACTION_CANCEL -> {
                view.removeCallbacks(hold)
                fingers=n-1
                if (e.actionMasked==MotionEvent.ACTION_UP && !moved && !consumed && e.eventTime-e.downTime<360L) {
                    when(maxFingers){
                        1 -> if(e.eventTime-tap<325L && hypot(cx-tx,cy-ty)<min(w,unit)*.09f){
                            send(5,cx/w,cy/unit)
                            tap=0
                        }else{tap=e.eventTime;tx=cx;ty=cy}
                        3 -> send(10,(startX/w-.5f)*2f,0f)
                        4 -> send(9,0f,0f)
                    }
                }
                return true
            }
        }
        x=cx;y=cy;span=radius;angle=a
        return true
    }
}
