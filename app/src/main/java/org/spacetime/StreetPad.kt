package org.spacetime

import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.drawable.GradientDrawable
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.TextView
import kotlin.math.hypot
import kotlin.math.roundToInt

/** Only active on the street. A second touch outside the stick can turn the camera. */
internal class StreetPad(private val host: Activity, private val send: (Int,Float,Float)->Unit) : FrameLayout(host) {
    private fun dp(v:Int) = (v*resources.displayMetrics.density).roundToInt()
    private var walking = false
    private val move = object : View(host) {
        var xAxis=0f
        var zAxis=0f
        val brush=Paint(Paint.ANTI_ALIAS_FLAG)
        override fun onDraw(canvas: Canvas) {
            val r=width*.47f
            canvas.translate(width*.5f,height*.5f)
            brush.color=0xb0132132.toInt()
            canvas.drawCircle(0f,0f,r,brush)
            brush.style=Paint.Style.STROKE
            brush.strokeWidth=dp(1).toFloat()
            brush.color=0x99dffffd.toInt()
            canvas.drawCircle(0f,0f,r*.76f,brush)
            brush.style=Paint.Style.FILL
            brush.color=if (hypot(xAxis,zAxis)>.76f) 0xffffcc8b.toInt() else 0xffa2ebe4.toInt()
            canvas.drawCircle(xAxis*r*.72f,-zAxis*r*.72f,r*.27f,brush)
        }
        @SuppressLint("ClickableViewAccessibility")
        override fun onTouchEvent(e:MotionEvent):Boolean {
            when(e.actionMasked){
                MotionEvent.ACTION_DOWN,MotionEvent.ACTION_MOVE -> {
                    val x=e.x-width*.5f
                    val z=height*.5f-e.y
                    val d=hypot(x,z)
                    val divisor=maxOf(width*.47f,d)
                    xAxis=if(d<width*.05f)0f else x/divisor
                    zAxis=if(d<width*.05f)0f else z/divisor
                    walking=true
                    send(36,xAxis,zAxis)
                    invalidate()
                }
                MotionEvent.ACTION_UP,MotionEvent.ACTION_CANCEL -> stop()
            }
            return true
        }
    }

    fun stop(){
        if(walking)send(36,0f,0f)
        walking=false
        move.xAxis=0f
        move.zAxis=0f
        move.invalidate()
    }

    private val column=LinearLayout(host).apply { orientation=LinearLayout.VERTICAL }
    private fun key(id:String,label:String,onClick:()->Unit):TextView {
        val b=TextView(host).apply {
            tag="player-$id"
            text=label
            textSize=14f
            gravity=Gravity.CENTER
            setTextColor(0xfff5f9ff.toInt())
            background=GradientDrawable().apply {
                cornerRadius=dp(14).toFloat()
                setColor(0xe018263a.toInt())
                setStroke(dp(1),0x668eeee3)
            }
            setOnClickListener { onClick() }
        }
        column.addView(b,LinearLayout.LayoutParams(dp(100),dp(44)).apply { topMargin=dp(4) })
        return b
    }
    private val chooser=key("menu","Acciones"){stop();choose()}
    private val duck=key("low","Agacharse"){send(37,-1f,0f)}
    private val parry=key("guard","Parry"){send(37,-2f,0f)}
    fun display(status:Int){
        if(status==0)stop()
        visibility=if(status==0)GONE else VISIBLE
        duck.text=if(status and 2!=0)"Levantarse" else "Agacharse"
        parry.text=if(status and 4!=0)"¡Ahora!" else "Parry"
        parry.setTextColor(if(status and 4!=0)0xffffca79.toInt() else 0xffb4eee9.toInt())
    }
    private fun choose(){
        val groups=arrayOf("Conversación y emociones","Acciones cotidianas","Movimiento y defensa")
        val ranges=listOf(0..22,23..30,31..35)
        val titles=arrayOf("Luna","Mafioso")
        AlertDialog.Builder(host).setTitle("Acciones en la calle")
            .setItems(arrayOf("Luna","Mafioso","Practicar parry","Saltar")){_,index->
                when(index){
                    2->send(37,36f,0f)
                    3->send(37,35f,0f)
                    else->AlertDialog.Builder(host).setTitle(titles[index]).setItems(groups){_,group->
                        val range=ranges[group]
                        val names=range.map { labels[it] }.toTypedArray()
                        AlertDialog.Builder(host).setTitle(groups[group]).setItems(names){_,row->
                            send(37,(range.first+row).toFloat(),index.toFloat())
                        }.show()
                    }.show()
                }
            }.show()
    }
    private val labels by lazy { host.assets.open("acciones.txt").bufferedReader().use { it.readLines() } }
    init {
        visibility=GONE
        move.tag="player-stick"
        move.contentDescription="Mover a Luna. Lleva el mando al borde para correr."
        addView(move,LayoutParams(dp(114),dp(114),Gravity.BOTTOM or Gravity.LEFT).apply {
            leftMargin=dp(12);bottomMargin=dp(56)
        })
        addView(column,LayoutParams(-2,-2,Gravity.BOTTOM or Gravity.RIGHT).apply {
            rightMargin=dp(14);bottomMargin=dp(56)
        })
    }
}
