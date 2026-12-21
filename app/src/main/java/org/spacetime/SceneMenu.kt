package org.spacetime

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.content.res.ColorStateList
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.graphics.drawable.RippleDrawable
import android.os.Build
import android.text.Editable
import android.text.TextWatcher
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.WindowInsets
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputMethodManager
import android.widget.BaseAdapter
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ListView
import android.widget.ScrollView
import android.widget.TextView
import java.io.IOException
import java.text.Normalizer
import java.util.Locale
import java.util.concurrent.Executors
import kotlin.math.roundToInt

private const val MATCH = ViewGroup.LayoutParams.MATCH_PARENT
private const val WRAP = ViewGroup.LayoutParams.WRAP_CONTENT
private val ink = Color.rgb(236, 245, 252)
private val secondary = Color.rgb(160, 184, 205)
private val cyan = Color.rgb(131, 225, 218)
private val gold = Color.rgb(248, 205, 142)

private enum class Mark { SUN, GALAXY, SKIES, CITY, DRONE, AIRPORT, ORBIT, PORTRAIT, PLANET, LAND, CAMERA, WEATHER, BACK, CLOSE, NEXT }

/** Small stroked astronomical symbols, normalized to a 32-unit square. */
private class Emblem(context: Context, val mark: Mark, tint: Int) : View(context) {
    private val pen = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        color = tint
        strokeWidth = 1.65f
        strokeCap = Paint.Cap.ROUND
        strokeJoin = Paint.Join.ROUND
    }
    private val cloud by lazy {
        Path().apply {
            moveTo(-7.5f,9f)
            cubicTo(-13.6f,9f,-13.6f,.4f,-7.3f,.4f)
            cubicTo(-5.5f,-7.1f,5.6f,-6.4f,6.7f,1f)
            cubicTo(13.6f,.4f,13.6f,9f,7.7f,9f)
            close()
        }
    }
    override fun onDraw(c: Canvas) {
        val unit = minOf(width, height) / 32f
        c.save()
        c.translate(width / 2f, height / 2f)
        c.scale(unit, unit)
        fun dot(x: Float, y: Float, radius: Float) {
            pen.style = Paint.Style.FILL
            c.drawCircle(x, y, radius, pen)
            pen.style = Paint.Style.STROKE
        }
        when (mark) {
            Mark.SUN -> {
                c.drawCircle(0f, 0f, 6.6f, pen)
                repeat(8) {
                    c.drawLine(0f, 10f, 0f, 12.5f, pen)
                    c.rotate(45f)
                }
            }
            Mark.GALAXY -> {
                dot(0f, 0f, 2.3f)
                repeat(3) {
                    c.drawArc(-10f,-5f,6f,9f,185f,151f,false,pen)
                    dot(10f, 5f, 1.35f)
                    c.rotate(120f)
                }
            }
            Mark.SKIES -> {
                c.drawArc(-10f,-9f,-1f,0f,126f,191f,false,pen)
                c.drawLine(-12f,-4.5f,-14f,-4.5f,pen)
                c.drawLine(-10.2f,-9.2f,-11.7f,-10.7f,pen)
                c.drawLine(-5.5f,-11f,-5.5f,-13f,pen)
                c.drawLine(-.8f,-9.2f,.7f,-10.7f,pen)
                c.drawPath(cloud,pen)
            }
            Mark.CITY -> {
                c.drawLine(-13f,10f,13f,10f,pen)
                c.drawRect(-10f,-3f,-4f,10f,pen)
                c.drawRect(-4f,-10f,4f,10f,pen)
                c.drawRect(4f,0f,10f,10f,pen)
                c.drawLine(0f,-13f,0f,-10f,pen)
                repeat(4) { dot(0f,-6f+4f*it,1f) }
                dot(-7f,1f,1f)
                dot(7f,4f,1f)
            }
            Mark.DRONE -> {
                c.drawCircle(0f,4f,3.5f,pen)
                c.drawRoundRect(-6f,-5f,6f,0f,2f,2f,pen)
                for (x in listOf(-10f,10f)) {
                    c.drawLine(x/2,-3f,x,-3f,pen)
                    c.drawLine(x,-3f,x,-7f,pen)
                    c.drawLine(x-3.5f,-7f,x+3.5f,-7f,pen)
                    c.drawLine(x/2,0f,x,7f,pen)
                }
            }
            Mark.AIRPORT -> {
                c.rotate(30f)
                c.drawLine(0f,-13f,0f,10f,pen)
                repeat(2) {
                    c.drawLine(0f,-5f,12f,2f,pen)
                    c.drawLine(0f,7f,4f,10f,pen)
                    c.scale(-1f,1f)
                }
            }
            Mark.ORBIT -> {
                c.rotate(-34f)
                c.drawOval(-13f,-6f,13f,6f,pen)
                c.rotate(86f)
                c.drawOval(-13f,-6f,13f,6f,pen)
                dot(0f, 0f, 2f)
                dot(13f, 0f, 2f)
            }
            Mark.PORTRAIT -> {
                c.drawCircle(-1f,-5f,5.1f,pen)
                c.drawArc(-11f,3f,9f,19f,180f,180f,false,pen)
                c.drawLine(10f,-9f,10f,-3f,pen)
                c.drawLine(7f,-6f,13f,-6f,pen)
            }
            Mark.PLANET -> {
                c.rotate(-25f)
                c.drawCircle(0f, 0f, 9f, pen)
                c.drawArc(-14f,-3.8f,14f,3.8f,-50f,280f,false,pen)
            }
            Mark.LAND -> {
                c.drawLine(-12f,3f,-4f,-10f,pen)
                c.drawLine(-4f,-10f,4f,3f,pen)
                c.drawLine(1f,-2f,5f,-7f,pen)
                c.drawLine(5f,-7f,12f,3f,pen)
                c.drawLine(-10f,6f,10f,6f,pen)
                c.drawLine(-5f,10f,5f,10f,pen)
            }
            Mark.CAMERA -> {
                c.drawCircle(0f,0f,10f,pen)
                dot(0f,0f,2.4f)
                repeat(4) {
                    c.drawLine(0f,7f,0f,13f,pen)
                    c.rotate(90f)
                }
            }
            Mark.WEATHER -> {
                c.drawLine(-12f,0f,7f,0f,pen)
                c.drawArc(3f,-8f,11f,0f,90f,-235f,false,pen)
                c.drawLine(-8f,5f,3f,5f,pen)
                c.drawArc(0f,5f,6f,11f,-90f,235f,false,pen)
                c.drawLine(-9f,-5f,-2f,-5f,pen)
            }
            Mark.BACK, Mark.NEXT -> {
                if (mark == Mark.BACK) c.rotate(180f)
                c.drawLine(-3f,-6f,3f,0f,pen)
                c.drawLine(3f,0f,-3f,6f,pen)
            }
            Mark.CLOSE -> {
                c.drawLine(-6f,-6f,6f,6f,pen)
                c.drawLine(-6f,6f,6f,-6f,pen)
            }
        }
        c.restore()
    }
}

private data class Destination(val tag: String, val label: String, val command: Int,
                               val x: Float = 0f, val y: Float = 0f)

// Stable order shared with the wardrobe shader. Swatches show the main or
// accent fabric; they are not affected by lighting in the 3D scene.
private val wardrobe = listOf(
    "Campus" to 0x33497B, "Café de otoño" to 0xA25C36,
    "Medianoche" to 0x292B46, "Día de campo" to 0x498869,
    "Paseo marítimo" to 0x457DAD, "Metro" to 0x39394B,
    "Pastelería" to 0xB65772, "Béisbol" to 0xA3343E,
    "Biblioteca" to 0x655446, "Sakura" to 0xB96082,
    "Cumbre" to 0xE17A32, "Bajo la lluvia" to 0xE3AC35,
    "Galería" to 0x466165, "Jardín de té" to 0x3D887F,
    "Festival" to 0x51498C, "Estudio" to 0x4F77A1,
    "Aeropuerto" to 0x8D9B9A, "Atletismo" to 0x258B90,
    "Invierno" to 0x932F46, "Escenario" to 0x59398D,
    "Pista de hielo" to 0x6DAFC8, "Ópera" to 0x20334A
)

private val ellenWardrobe = listOf(
    "Gato estelar" to 0xC9AC95, "Cuentos del bosque" to 0x424330,
    "Monarca" to 0xDA702C, "Roble" to 0x435932,
    "Hojas de otoño" to 0x64553C, "Original sin cola" to 0x292830
)

private enum class PlaceSource(val file: String, val offset: Int, val prefix: String, val title: String, val hint: String) {
    TOWNS("towns.bin",0,"city","Modelos urbanos","Buscar localidad o país"),
    FLIGHTS("flights.tsv",100000,"flight","Vuelos de dron","Buscar vuelo o país"),
    SURVEYS("surveys.tsv",150000,"survey","Maquetas de escaneos 3D","Buscar edificio o monumento"),
    BLOCKS("blocks.tsv",200000,"block","Barrios cartografiados","Buscar barrio o ciudad"),
    AIRFIELDS("airfields.tsv",300000,"airfield","Aeropuertos","Nombre, código, país o pista")
}

private data class Place(val line: Int, val name: String, val detail: String, val key: String)

// Cache only immutable catalog entries, never a view or an Activity. Reading,
// indexing and filtering run on one worker, separate from rendering and input.
private object Places {
    val worker = Executors.newSingleThreadExecutor()
    private val cache = mutableMapOf<String,List<Place>>()
    private val marks = Regex("\\p{M}+")
    fun fold(value: String): String =
        Normalizer.normalize(value.lowercase(Locale.ROOT),Normalizer.Form.NFD).replace(marks,"")

    fun load(context: Context, source: PlaceSource): List<Place> {
        val col = if (source == PlaceSource.TOWNS) 3 else 0
        val airport = source == PlaceSource.AIRFIELDS
        return cache.getOrPut(source.file) {
            val countries = mutableMapOf<String,String>()
            val spanish = Locale("es")
            context.assets.open(source.file).bufferedReader(Charsets.UTF_8).useLines { lines ->
                lines.mapIndexedNotNull { index,line ->
                    val fields = line.split('\t',limit=if (airport) 11 else col+3)
                    if (fields.size < col+2 || fields[col].isBlank()) return@mapIndexedNotNull null
                    val name = fields[col].trim()
                    val detail = if (airport) {
                        if (fields.size < 10) return@mapIndexedNotNull null
                        // Each row describes one runway. Indices stay tied to
                        // the original file, including after a search.
                        val country = countries.getOrPut(fields[8]) {
                            Locale("",fields[8]).getDisplayCountry(spanish)
                        }
                        listOf(fields[1],fields[9],country,"Pista ${fields[7]}")
                            .filter { it.isNotBlank() && it != "-" }.joinToString(" · ")
                    } else fields[col+1].trim()
                    Place(index+1,name,detail,fold("$name $detail"))
                }.toList()
            }
        }
    }
}

/** An in-window modal preserves the current immersive SurfaceView and its Vulkan swapchain. */
internal class SceneMenu(
    private val activity: Activity,
    private val send: (Int, Float, Float) -> Unit,
    private val close: () -> Unit
) : FrameLayout(activity) {
    private val launcher = requireNotNull(activity.window.decorView.findViewWithTag<SceneMenuButton>("scene-menu"))
    private val density = resources.displayMetrics.density
    private fun dp(value: Int) = (value * density).roundToInt()
    private val card = object : LinearLayout(activity) {
        override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
            val w = minOf(MeasureSpec.getSize(widthMeasureSpec), dp(480))
            val h = minOf(MeasureSpec.getSize(heightMeasureSpec), dp(666))
            super.onMeasure(MeasureSpec.makeMeasureSpec(w, MeasureSpec.EXACTLY),
                MeasureSpec.makeMeasureSpec(h, MeasureSpec.AT_MOST))
        }
    }
    private var removeBackCallback: (() -> Unit)? = null
    private var dismissed = false
    private lateinit var list: LinearLayout

    init {
        tag = "menu-overlay"
        setBackgroundColor(0x83010812.toInt())
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
        setOnClickListener { dismiss() }
        isMotionEventSplittingEnabled = false
        setPadding(dp(16), dp(24), dp(16), dp(24))
        setOnApplyWindowInsetsListener { _, insets ->
            val cutout = insets.displayCutout
            val bars = if (Build.VERSION.SDK_INT >= 30) {
                insets.getInsets(WindowInsets.Type.systemBars() or WindowInsets.Type.displayCutout())
            } else {
                @Suppress("DEPRECATION")
                insets.systemWindowInsets
            }
            val keyboard = if (Build.VERSION.SDK_INT >= 30) insets.getInsets(WindowInsets.Type.ime()).bottom else 0
            setPadding(dp(16) + maxOf(bars.left, cutout?.safeInsetLeft ?: 0),
                dp(14) + maxOf(bars.top, cutout?.safeInsetTop ?: 0),
                dp(16) + maxOf(bars.right, cutout?.safeInsetRight ?: 0),
                dp(14) + maxOf(keyboard,bars.bottom, cutout?.safeInsetBottom ?: 0))
            insets
        }
        card.orientation = LinearLayout.VERTICAL
        card.isClickable = true
        card.importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
        card.elevation = dp(10).toFloat()
        card.background = GradientDrawable(GradientDrawable.Orientation.TL_BR,
            intArrayOf(0xfa12283d.toInt(),0xfc0b1929.toInt(),0xfc081321.toInt())).apply {
            cornerRadius = dp(25).toFloat()
            setStroke(dp(1),0x37577f99)
        }
        card.clipToOutline = true
        addView(card, LayoutParams(MATCH,WRAP,Gravity.CENTER))
        if (launcher.inStudio) characters() else home()
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        if (Build.VERSION.SDK_INT >= 33) {
            val dispatcher = activity.onBackInvokedDispatcher
            val callback = android.window.OnBackInvokedCallback { dismiss() }
            dispatcher.registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, callback)
            removeBackCallback = { dispatcher.unregisterOnBackInvokedCallback(callback) }
        }
        requestApplyInsets()
    }
    override fun onDetachedFromWindow() {
        removeBackCallback?.invoke()
        removeBackCallback = null
        super.onDetachedFromWindow()
    }
    fun dismiss() {
        if (!dismissed) {
            hideKeyboard()
            dismissed = true
            close()
        }
    }
    private fun hideKeyboard() {
        if (findFocus() is EditText) {
            context.getSystemService(InputMethodManager::class.java)?.hideSoftInputFromWindow(windowToken,0)
            findFocus()?.clearFocus()
        }
    }

    private fun text(label: String, size: Float, color: Int, medium: Boolean = false) =
        TextView(context).apply {
            text = label
            setTextSize(TypedValue.COMPLEX_UNIT_SP, size)
            setTextColor(color)
            if (medium) typeface = Typeface.create("sans-serif-medium", Typeface.NORMAL)
            includeFontPadding = false
        }

    private fun pressable(view: View, key: String, fill: Int = Color.TRANSPARENT, action: () -> Unit) {
        view.tag = key
        view.isFocusable = true
        view.background = RippleDrawable(ColorStateList.valueOf(0x3972e2e3),
            GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(fill)
                if (fill != Color.TRANSPARENT) setStroke(dp(1),0x194c92b4)
            }, GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(Color.WHITE)
            })
        view.setOnClickListener { if (!dismissed) action() }
    }

    private fun headerButton(mark: Mark, key: String, label: String, action: () -> Unit) =
        FrameLayout(context).apply {
            contentDescription = label
            addView(Emblem(context,mark,ink),LayoutParams(dp(27),dp(27),Gravity.CENTER))
            pressable(this,key,action = action)
        }

    private fun page(title: String, root: Boolean = false, selector: View? = null,
                     parentTitle: String = "Atlas", back: () -> Unit = ::home) {
        card.removeAllViews()
        card.accessibilityPaneTitle = title
        val heading = LinearLayout(context).apply {
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(if (root) 22 else 5),dp(13),dp(9),dp(13))
        }
        if (selector != null) heading.addView(headerButton(Mark.BACK,"menu-back","Ciudades") {
            hideKeyboard()
            cities()
        },dp(48),dp(48))
        else if (!root) heading.addView(headerButton(Mark.BACK,"menu-back",parentTitle,back),dp(48),dp(48))
        val titles = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            addView(text("SPACETIME",10.5f,cyan,true).apply { letterSpacing = .23f })
            addView(text(title,if (root) 26f else 21f,ink,true).apply {
                setPadding(0,dp(4),0,0)
                isAccessibilityHeading = true
            })
        }
        heading.addView(titles,LinearLayout.LayoutParams(0,WRAP,1f))
        heading.addView(headerButton(Mark.CLOSE,"menu-close","Cerrar",::dismiss),dp(48),dp(48))
        card.addView(heading,MATCH,WRAP)
        card.addView(View(context).apply { setBackgroundColor(0x253d718e) },MATCH,dp(1))
        if (selector != null) {
            card.addView(selector,MATCH,WRAP)
            return
        }
        list = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(11),dp(6),dp(11),dp(12))
        }
        val scroll = ScrollView(context).apply {
            tag = "menu-scroll"
            addView(list,MATCH,WRAP)
            isVerticalScrollBarEnabled = true
            overScrollMode = OVER_SCROLL_IF_CONTENT_SCROLLS
        }
        card.addView(scroll,MATCH,WRAP)
    }

    private fun category(mark: Mark, key: String, title: String, detail: String, open: () -> Unit) {
        val line = LinearLayout(context).apply {
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(10),dp(10),dp(7),dp(10))
            minimumHeight = dp(65)
            contentDescription = "$title. $detail"
        }
        val color = when (mark) {
            Mark.SUN -> gold
            Mark.GALAXY -> Color.rgb(160,197,250)
            Mark.SKIES -> Color.rgb(253,183,153)
            Mark.CITY -> gold
            Mark.LAND -> Color.rgb(155,220,175)
            Mark.ORBIT -> Color.rgb(194,181,250)
            Mark.PORTRAIT -> Color.rgb(242,182,206)
            else -> cyan
        }
        line.addView(Emblem(context,mark,color),dp(29),dp(29))
        val copy = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(14),0,dp(5),0)
            addView(text(title,16f,ink,true))
            addView(text(detail,12.5f,secondary).apply { setPadding(0,dp(3),0,0) })
        }
        line.addView(copy,LinearLayout.LayoutParams(0,WRAP,1f))
        line.addView(Emblem(context,Mark.NEXT,secondary),dp(22),dp(22))
        pressable(line,"menu-$key",action=open)
        list.addView(line,MATCH,WRAP)
    }

    private fun home() {
        page("Atlas",root=true)
        val flight = LinearLayout(context).apply {
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(15),dp(13),dp(12),dp(13))
            contentDescription = "Atlas libre. Explorar el universo."
            addView(Emblem(context,Mark.ORBIT,cyan),dp(34),dp(34))
            val title = text("Atlas libre",19f,ink,true).apply { setPadding(dp(14),0,0,0) }
            addView(title,LinearLayout.LayoutParams(0,WRAP,1f))
            addView(Emblem(context,Mark.NEXT,cyan),dp(25),dp(25))
        }
        pressable(flight,"atlas-free",0xcc185156.toInt()) {
            send(33,0f,0f)
            dismiss()
        }
        list.addView(flight,LinearLayout.LayoutParams(MATCH,WRAP).apply {
            setMargins(dp(3),dp(6),dp(3),dp(3))
        })
        category(Mark.CITY,"luna","Jugar con Luna","Atlas · Mando, carrera y parry") {
            send(35,0f,0f)
            dismiss()
        }
        section("Puntos de interés")
        tour("poi",33,1,"Tierra","Saturno","Galaxia","Nebulosa","Encuentros")
        category(Mark.PORTRAIT,"characters","Personajes","Peinados, vestuario y movimiento") {
            characterCommand(0)
        }
        paperCharacters()
        category(Mark.CAMERA,"camera","Controles","Cámara, tiempo y cuadrícula",::controls)
        section("Destinos")
        category(Mark.GALAXY,"atlas","Catálogo celeste","Estrellas, nebulosas y galaxias",::atlas)
        category(Mark.SUN,"solar","Sistema Solar","Planetas, Luna y cuerpos menores",::solar)
        category(Mark.PLANET,"worlds","Nuevos mundos","Sistemas generados",::worlds)
        section("Paisajes y atmósferas")
        category(Mark.SKIES,"skies","Cielos","Crepúsculos, nubes y lluvia",::skies)
        category(Mark.LAND,"land","Tierra dinámica","Océanos, atmósfera y relieve",::land)
        category(Mark.CITY,"cities","Ciudades","Barrios, aeropuertos y vuelos de dron",::cities)
        category(Mark.WEATHER,"weather","Clima y mapas","Atmósferas y registros terrestres",::weather)
        visit()
        phenomena()
    }

    private fun characterCommand(control: Int, choice: Int = 0) {
        launcher.inStudio = control != 8
        if (control in 1..7 || control == 9) launcher.studioSelection[control] = choice
        if (control == 3 || control == 9 || control == 4 && choice >= 2 || control == 5 && choice == 3)
            launcher.studioSelection[7] = 1
        if (control == 1 && choice >= 3) {
            launcher.studioSelection[7] = 1
            launcher.studioSelection[6] = 0
        }
        if (control == 1 || control == 8) launcher.studioScroll = 0
        send(34,control.toFloat(),choice.toFloat())
        dismiss()
    }

    private fun swatch(rgb: Int) = View(context).apply {
        background = GradientDrawable().apply {
            shape = GradientDrawable.OVAL
            setColor(rgb or Color.BLACK)
            setStroke(dp(1),0x66ffffff)
        }
    }

    private fun characterOptions(control: Int, key: String, labels: List<String>, columns: Int = 2) {
        val outfits = when (control) {
            3 -> wardrobe
            9 -> ellenWardrobe
            else -> null
        }
        labels.indices.chunked(columns).forEach { group ->
            val row = LinearLayout(context)
            for (index in group) {
                val active = launcher.studioSelection[control] == index
                val featured = control == 1 && index == 2
                val option = LinearLayout(context).apply {
                    gravity = Gravity.CENTER
                    minimumHeight = dp(48)
                    setPadding(dp(7),dp(9),dp(7),dp(9))
                    contentDescription = labels[index]
                    isSelected = active
                    if (outfits != null) addView(swatch(outfits[index].second),dp(13),dp(13))
                    val label = if (active) "✓  " + labels[index] else labels[index]
                    val tint = when {
                        active -> cyan
                        featured -> Color.rgb(249,195,215)
                        else -> ink
                    }
                    val caption = text(label,14f,tint,true).apply {
                        gravity = if (outfits != null) Gravity.START else Gravity.CENTER
                        if (outfits != null) setPadding(dp(8),0,0,0)
                    }
                    addView(caption,LinearLayout.LayoutParams(0,WRAP,1f))
                }
                val fill = when {
                    active -> 0xcc185156.toInt()
                    featured -> 0x99532e48.toInt()
                    else -> 0x711b354c
                }
                pressable(option,"char-$key-$index",fill) {
                    characterCommand(control,index)
                }
                row.addView(option,LinearLayout.LayoutParams(0,MATCH,1f).apply {
                    setMargins(dp(3),dp(3),dp(3),dp(3))
                })
            }
            list.addView(row,MATCH,WRAP)
        }
    }

    private fun clothes() {
        page("Vestuario",parentTitle="Personajes",back=::characters)
        val ellen = launcher.studioSelection[1] == 2
        val control = if (ellen) 9 else 3
        val key = if (ellen) "fashion" else "outfit"
        val outfits = if (ellen) ellenWardrobe else wardrobe
        section(if (ellen) "Ellen · V2" else "Conjuntos")
        characterOptions(control,key,outfits.map { it.first })
        val selected = list.findViewWithTag<View>("char-$key-${launcher.studioSelection[control]}")
        selected?.post {
            selected.requestRectangleOnScreen(android.graphics.Rect(0,0,selected.width,selected.height),true)
        }
    }

    private fun characterStyling(selected: IntArray) {
        val ellen = selected[1] == 2
        if (!ellen) {
            section("Peinado")
            val styles = if (selected[1] == 0) listOf("Coleta baja","Bob recto","Ondas largas")
                else listOf("Flequillo lateral","Corto en punta","Moño alto")
            characterOptions(2,"hair",styles,3)
        }
        val (outfit,rgb) = if (ellen) ellenWardrobe[selected[9]] else wardrobe[selected[3]]
        val outfitLink = LinearLayout(context).apply {
            gravity = Gravity.CENTER_VERTICAL
            minimumHeight = dp(54)
            setPadding(dp(14),dp(9),dp(10),dp(9))
            contentDescription = "Vestuario. $outfit"
            addView(text("Vestuario",15f,ink,true))
            val label = text(outfit,14f,secondary).apply {
                setPadding(dp(8),0,dp(8),0)
                gravity = Gravity.END
            }
            addView(label,LinearLayout.LayoutParams(0,WRAP,1f))
            addView(swatch(rgb),dp(15),dp(15))
            addView(Emblem(context,Mark.NEXT,cyan),dp(24),dp(24))
        }
        pressable(outfitLink,"char-wardrobe",0x8533475a.toInt(),::clothes)
        list.addView(outfitLink,LinearLayout.LayoutParams(MATCH,WRAP).apply {
            setMargins(dp(3),dp(11),dp(3),dp(3))
        })
    }

    private fun paperCharacters() {
        category(Mark.PORTRAIT,"paper","Personajes 2D","Hora punta · Escena y fichas de vestuario") {
            activity.startActivity(Intent(activity, PaperActivity::class.java))
        }
    }

    private fun characters() {
        page("Personajes",parentTitle="Volver al Atlas",back={ characterCommand(8) })
        paperCharacters()
        val selected = launcher.studioSelection
        section("Modelo")
        characterOptions(1,"sex",listOf("Mujer · V1","Hombre","Ellen · V2","Mujer low poly","Hombre low poly"))
        val staticModel = selected[1] >= 3
        if (!staticModel) characterStyling(selected)
        if (selected[1] == 2) {
            list.addView(text("Ellen Joe v3 (maid) ZZZ SFM · Someone · Sketchfab CC BY 4.0",13f,secondary).apply {
                tag = "char-ellen-credit"
                setPadding(dp(9),dp(8),dp(9),dp(4))
            },MATCH,WRAP)
        }
        section("Encuadre")
        characterOptions(7,"frame",listOf("Retrato","Cuerpo","Mano","Perfil"))
        if (staticModel) {
            section("Visualización")
            characterOptions(6,"display",listOf("Color","Malla"))
        } else {
            section("Movimiento")
            characterOptions(4,"motion",listOf("Estático","Reposo","Caminar","Correr","Prueba articular"))
            section("Entorno")
            characterOptions(5,"environment",listOf("Calma","Viento","Lluvia","En el agua"))
            section("Visualización")
            characterOptions(6,"display",listOf("Color","Malla","Pesos y esqueleto","UV"))
            if (selected[1] != 2) {
                list.addView(text("Base femenina de David Onizaki · Sketchfab · CC BY 4.0\nMalla y rig adaptados para SPACETIME",13f,secondary).apply { setPadding(dp(14),dp(12),dp(14),0) })
            }
        }
        val tip = if (staticModel) "Modelo estático. Arrastra para girar y usa dos dedos para acercarte o desplazar la cámara."
            else "Arrastra para girar. Con dos dedos, ajusta el zoom o desplaza la cámara. Toca con cuatro dedos para pausar."
        list.addView(text(tip,13f,secondary).apply {
            setPadding(dp(8),dp(12),dp(8),dp(12))
        },MATCH,WRAP)
        val leave = text("Volver al Atlas",15f,ink,true).apply {
            gravity = Gravity.CENTER
            minimumHeight = dp(48)
        }
        pressable(leave,"char-atlas",0x711b354c) { characterCommand(8) }
        list.addView(leave,MATCH,WRAP)
        val scroll = list.parent as ScrollView
        val position = launcher.studioScroll
        scroll.setOnScrollChangeListener { _,_,y,_,_ -> launcher.studioScroll = y }
        if (position > 0) scroll.post { scroll.scrollTo(0,position) }
    }

    private fun section(label: String) {
        list.addView(text(label,13f,cyan,true).apply {
            setPadding(dp(7),dp(13),dp(7),dp(6))
            isAccessibilityHeading = true
        },MATCH,WRAP)
    }

    private fun choices(vararg items: Destination) {
        items.toList().chunked(2).forEach { pair ->
            val line = LinearLayout(context)
            for (item in pair) {
                val button = text(item.label,14f,ink,true).apply {
                    minimumHeight = dp(48)
                    gravity = Gravity.CENTER
                    setPadding(dp(7),dp(9),dp(7),dp(9))
                }
                pressable(button,item.tag,0x711b354c) {
                    send(item.command,item.x,item.y)
                    dismiss()
                }
                line.addView(button,LinearLayout.LayoutParams(0,MATCH,1f).apply {
                    setMargins(dp(3),dp(3),dp(3),dp(3))
                })
            }
            list.addView(line,MATCH,WRAP)
        }
    }

    private fun scene(id: Int, title: String) = Destination("scene-$id",title,14,id.toFloat())
    private fun tour(prefix: String, command: Int, first: Int, vararg names: String) {
        choices(*names.mapIndexed { i,name ->
            Destination("$prefix-${first+i}",name,command,(first+i).toFloat())
        }.toTypedArray())
    }
    private fun visit() {
        section("Fenómenos simulados en este lugar")
        choices(Destination("visit","Visitar fenómeno",18),
            Destination("return-atlas","Regresar al punto de partida",19))
    }
    private fun lunarShortcut() {
        choices(Destination("earth-moon","Luna desde la Tierra",31,2f))
    }
    private fun solar() {
        page("Sistema Solar")
        choices(scene(1,"Vista del sistema"))
        lunarShortcut()
        section("Seguir un cuerpo")
        tour("solar",15,1,"Sol","Mercurio","Venus","Tierra","Marte","Júpiter","Saturno",
            "Urano","Neptuno","Luna","Ceres","Vesta","Cometa Halley","Plutón")
        section("Al seguir un gigante gaseoso")
        choices(Destination("rings","Ver anillos",10,1f),Destination("entry","Entrada atmosférica",10,-1f))
        visit()
    }
    private fun atlas() {
        page("Catálogo celeste")
        choices(scene(2,"Vista de la Vía Láctea"))
        section("Nebulosas, remanentes y cuásares")
        list.addView(text("Las reconstrucciones en 3D son ilustrativas.",13f,secondary).apply {
            setPadding(dp(7),0,dp(7),dp(7))
        })
        tour("nebula",28,15,"Mano de Dios · MSH 15-52")
        tour("nebula",28,1,"Reloj de Arena (MyCn18)","Anillo del Sur","Cuásar 3C 273",
            "Remanente Pa 30","Hélice","Pilares de la Creación","Orión","Barnard 86",
            "Carina","Laguna","Roseta","Tarántula")
        tour("nebula",28,13,"Otra nebulosa procedural","M87* · agujero negro")
        section("Escalas del universo")
        tour("cosmos",23,6,"Viaje al fondo de microondas")
        list.addView(text("Separa los dedos para pasar de la Vía Láctea a la red cósmica y el fondo de microondas. Júntalos para volver.",13f,secondary).apply {
            setPadding(dp(7),dp(5),dp(7),dp(7))
        })
        tour("cosmos",23,1,"Vía Láctea","Grupo Local","Región de Virgo","Red cósmica",
            "Horizonte observable")
        section("Destinos del catálogo")
        tour("atlas",16,0,"Sagitario A*","Nebulosa de Orión","Pléyades","Andrómeda",
            "Triángulo","Gran Nube de Magallanes","Pequeña Nube de Magallanes","M87",
            "Omega Centauri","Nebulosa del Cangrejo","Remolino","Cúmulo de Hércules",
            "Próxima Centauri","TRAPPIST-1","TRAPPIST-1 e","Próxima b")
        visit()
    }
    private fun worlds() {
        page("Nuevos mundos")
        section("Sistemas generados por el simulador")
        choices(Destination("system-prev","Sistema anterior",17,-1f),
            Destination("system-next","Sistema siguiente",17,1f),
            Destination("planet-next","Siguiente planeta",17))
        visit()
    }
    private fun phenomena() {
        section("Gravedad y estrellas")
        choices(scene(0,"Disrupción de marea"),scene(15,"Fusión de agujeros negros"),
            scene(4,"Choque de estrellas"),scene(9,"Supernova"),
            scene(16,"Púlsar"),scene(18,"Nova"),
            scene(14,"Estrella binaria"),scene(17,"Sistema triple"))
        section("Impactos y órbitas")
        choices(scene(8,"Asteroide"),scene(6,"Colisión de planetas"),
            scene(11,"Lluvia de meteoros"),scene(12,"Planeta resistente"),
            scene(10,"Hielo y fuego"),scene(21,"Entrada atmosférica"))
        section("Formación y evolución")
        choices(scene(3,"Disco protoplanetario"),scene(5,"Colapso gravitacional"),
            scene(13,"Agregación"),scene(19,"Gigante gaseoso"),
            scene(20,"Enana roja"),scene(7,"Encuentro galáctico"))
    }
    private fun controls() {
        page("Controles")
        section("Tiempo")
        choices(Destination("pause","Pausar o continuar",9))
        choices(Destination("slower","Más lento",8,-.6931472f),Destination("faster","Más rápido",8,.6931472f))
        choices(Destination("day-night","Día y noche",31,1f),Destination("normal-time","Ritmo normal",31,0f))
        list.addView(text("«Día y noche» recorre un día medio en un minuto de simulación. Elige primero un planeta, la Luna, un cielo o una ciudad.",13f,secondary).apply {
            setPadding(dp(7),dp(4),dp(7),dp(6))
        })
        section("Cámara")
        lunarShortcut()
        choices(Destination("anchor","Anclar al centro",5,.5f,.5f),Destination("release","Soltar anclaje",22),
            Destination("zoom-in","Acercar",3,.45f),Destination("zoom-out","Alejar",3,-.45f),
            Destination("spin","Girar el cuerpo",11,.7853982f),Destination("roll","Girar la cámara",4,.35f))
        choices(Destination("horizon","Horizonte u órbita",25))
        choices(Destination("left","Izquierda",1,.25f),Destination("right","Derecha",1,-.25f),
            Destination("up","Arriba",1,0f,.23f),Destination("down","Abajo",1,0f,-.23f))
        section("Espacio-tiempo")
        choices(Destination("grid","Mostrar u ocultar la cuadrícula",6))
    }
    private fun cityNote(label: String) {
        list.addView(text(label,13f,secondary).apply {
            setPadding(dp(7),dp(4),dp(7),dp(8))
        })
    }
    private fun cities() {
        page("Ciudades")
        section("Elegir un destino")
        category(Mark.CITY,"city-models",PlaceSource.TOWNS.title,
            "Localidades reales con calles y edificios simulados.") { placeSelector(PlaceSource.TOWNS) }
        category(Mark.AIRPORT,"city-airfields",PlaceSource.AIRFIELDS.title,
            "Pistas reales con entorno simulado.") { placeSelector(PlaceSource.AIRFIELDS) }
        category(Mark.DRONE,"city-flights",PlaceSource.FLIGHTS.title,
            "Relieve y color reconstruidos a partir de vuelos de dron.") { placeSelector(PlaceSource.FLIGHTS) }
        category(Mark.CITY,"city-surveys",PlaceSource.SURVEYS.title,
            "Patrimonio y salas en papel a partir de fotogrametría.") { placeSelector(PlaceSource.SURVEYS) }
        category(Mark.CITY,"city-blocks",PlaceSource.BLOCKS.title,
            "Calles y edificios de mapas municipales con acabados simulados.") { placeSelector(PlaceSource.BLOCKS) }
        choices(Destination("city-runway","Pista de despegue del aeropuerto actual",30,-13f))
        section("Explorar la ciudad actual")
        choices(Destination("city-street","A pie de calle",30,-1f),
            Destination("city-aerial","Vista aérea",30,-2f),
            Destination("city-close","Vista cercana",30,-5f),
            Destination("city-spin","Girar alrededor",30,-3f))
        cityNote("En los vuelos sin suelo transitable, la vista de calle se acerca desde el aire.")
        section("Lugares simulados")
        choices(Destination("city-plaza","Plaza e iglesia",30,-7f),
            Destination("city-gallery","Galería",30,-8f),
            Destination("city-house","Interior de una casa",30,-9f),
            Destination("city-bridge","Puente y canal",30,-10f),
            Destination("city-library","Biblioteca de los arcos",30,-15f),
            Destination("city-station","Estación elevada",30,-16f),
            Destination("city-belfry","Barrio del campanario",30,-25f))
        section("Interiores de la ciudad")
        choices(Destination("city-dwelling","Vivienda",30,-17f),
            Destination("city-tailor","Sastrería",30,-18f),
            Destination("city-cafe","Cafetería",30,-19f),
            Destination("city-books","Librería",30,-20f),
            Destination("city-painter","Estudio de pintura",30,-21f),
            Destination("city-exhibit","Sala de exposiciones",30,-22f),
            Destination("city-plants","Floristería",30,-23f),
            Destination("city-records","Tienda de discos",30,-24f),
            Destination("city-row","Casas de papel",30,-27f), Destination("city-loft","Casa con altillo",30,-28f),
            Destination("city-next","Recorrer interiores",30,-26f))
        cityNote("Repite una categoría para visitar otro local. Elige Jugar con Luna para explorar desde dentro.")
        section("Clima y electricidad")
        choices(Destination("city-clear","Despejado",32,0f),
            Destination("city-rain","Lluvia",32,1f),
            Destination("city-tornado","Tornado",32,2f),
            Destination("city-hurricane","Huracán",32,3f),
            Destination("city-power","Corte y reparación de la red eléctrica",32,4f))
        cityNote("La población, la red eléctrica y los fenómenos meteorológicos son simulados.")
        section("Viajar al destino actual")
        choices(Destination("city-approach","Empezar en órbita",30,-12f),
            Destination("city-descent","Descenso automático",30,-14f))
        cityNote("Desde la órbita, separa dos dedos para acercarte y entrar en la ciudad. En la vista aérea, júntalos para alejarte y salir.")
        section("Desde la Tierra")
        choices(Destination("city-nearest","Ciudad más cercana al centro de la vista",30,-4f),
            Destination("city-terrain","Terreno en el punto de la Tierra",30,-6f))
        cityNote("El terreno se simula en el punto observado, incluso sobre el océano.")
        choices(Destination("city-orbit","Volver a órbita",30))
    }

    private fun placeSelector(source: PlaceSource) {
        val body = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            // Keep the search field stationary as the result count shrinks.
            minimumHeight = dp(570)
            setPadding(dp(14),dp(12),dp(14),dp(10))
        }
        val query = EditText(context).apply {
            tag = "city-search"
            hint = source.hint
            minimumHeight = dp(48)
            setSingleLine(true)
            imeOptions = EditorInfo.IME_ACTION_SEARCH or EditorInfo.IME_FLAG_NO_EXTRACT_UI
            setTextSize(TypedValue.COMPLEX_UNIT_SP,15f)
            setTextColor(ink)
            setHintTextColor(secondary)
            setPadding(dp(13),dp(8),dp(13),dp(8))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(0x65020812)
                setStroke(dp(1),0x665f9cae)
            }
            setOnEditorActionListener { _,_,_ -> hideKeyboard(); true }
        }
        val status = text("Cargando destinos…",13f,cyan,true).apply {
            tag = "city-status"
            setPadding(dp(8),dp(10),dp(8),dp(6))
            accessibilityLiveRegion = ACCESSIBILITY_LIVE_REGION_POLITE
        }
        val rows = object : BaseAdapter() {
            var places = emptyList<Place>()
            override fun getCount() = places.size
            override fun getItem(position: Int) = places[position]
            override fun getItemId(position: Int) = getItem(position).line.toLong()
            override fun hasStableIds() = true
            override fun getView(position: Int, convertView: View?, parent: ViewGroup): View {
                val row = convertView as? LinearLayout ?: LinearLayout(context).apply {
                    orientation = LinearLayout.VERTICAL
                    minimumHeight = dp(56)
                    gravity = Gravity.CENTER_VERTICAL
                    setPadding(dp(10),dp(7),dp(10),dp(7))
                    addView(text("",16f,ink,true),MATCH,WRAP)
                    addView(text("",13f,secondary),MATCH,WRAP)
                }
                val item = getItem(position)
                row.tag = "${source.prefix}-${item.line}"
                (row.getChildAt(0) as TextView).text = item.name
                (row.getChildAt(1) as TextView).text = item.detail
                return row
            }
        }
        val results = ListView(context).apply {
            tag = "city-results"
            adapter = rows
            divider = android.graphics.drawable.ColorDrawable(0x253d718e)
            dividerHeight = dp(1)
            setOnItemClickListener { _,_,_,id ->
                if (!isEnabled || dismissed) return@setOnItemClickListener
                val offset = source.offset
                send(30,(id + offset).toFloat(),0f)
                dismiss()
            }
        }
        body.addView(query,MATCH,WRAP)
        body.addView(status,MATCH,WRAP)
        body.addView(results,MATCH,MATCH)
        page(source.title,selector=body)

        val app = context.applicationContext
        var revision = 0
        fun filter(value: String) {
            val request = ++revision
            results.isEnabled = false
            Places.worker.execute {
                val words = Places.fold(value).split(' ').filter(String::isNotBlank)
                val matches = try {
                    val all = Places.load(app,source)
                    if (words.isEmpty()) all else all.filter { place -> words.all { it in place.key } }
                } catch (_: IOException) { null }
                activity.runOnUiThread {
                    if (revision != request || !body.isAttachedToWindow) return@runOnUiThread
                    rows.places = matches.orEmpty()
                    rows.notifyDataSetChanged()
                    results.setSelection(0)
                    results.isEnabled = true
                    status.text = when {
                        matches == null && source == PlaceSource.FLIGHTS -> "Este paquete no incluye vuelos de dron."
                        matches == null -> "No se pudo abrir el catálogo local."
                        matches.isEmpty() -> "Sin resultados. Prueba con otro nombre."
                        source == PlaceSource.AIRFIELDS -> if (matches.size == 1) "1 pista" else "${matches.size} pistas"
                        matches.size == 1 -> "1 destino"
                        else -> "${matches.size} destinos"
                    }
                }
            }
        }
        query.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
            override fun afterTextChanged(s: Editable?) = filter(s.toString())
        })
        filter("")
    }

    private fun skies() {
        page("Cielos")
        section("Luz y nubes")
        list.addView(text("Elige un cielo simulado para el planeta anclado. Si no hay uno compatible, verás el cielo de la Tierra.",13f,secondary).apply {
            setPadding(dp(7),0,dp(7),dp(7))
        })
        tour("sky",29,1,"Crepúsculo azul con horizonte naranja")
        tour("sky",29,2,"Hora violeta","Nubes doradas","Frente de lluvia","Cúmulos en cielo azul")
        section("Atardecer y noche")
        tour("sky",29,6,"Rosa en el parque","Altocúmulos y Luna","Farolas al ocaso",
            "Reflejos de ciudad","Avenida de noche")
        section("Accesos rápidos")
        choices(Destination("sky-earth","Tierra",29,1f,4f),
            Destination("sky-mars","Marte",29,3f,5f),
            Destination("sky-venus","Venus",29,3f,3f),
            Destination("sky-jupiter","Júpiter",29,4f,6f),
            Destination("sky-world","Mundo procedural",29,5f,-1f))
        choices(Destination("sky-orbit","Volver a órbita",29))
    }
    private fun land() {
        page("Tierra dinámica")
        section("Agua y suelo")
        tour("land",27,1,"Playa y oleaje","Río, cascada y lago","Terremoto y tsunami",
            "Deslizamiento de tierra")
        section("Atmósfera")
        tour("land",27,5,"Nubes y sombras","Tormenta eléctrica","Tormenta de arena",
            "Nieve","Niebla costera")
        section("Relieve y continentes")
        tour("land",27,10,"Pangea y deriva continental","Himalaya","Acantilado")
        weatherMaps()
    }
    private fun weatherMaps() {
        section("Mostrar u ocultar mapas de la Tierra")
        choices(Destination("temperature","Temperatura",24,3f),Destination("winds","Vientos",24,4f))
    }
    private fun weather() {
        page("Clima y mapas")
        section("Atmósfera simulada")
        choices(Destination("climate","Activar o desactivar el clima",20))
        choices(Destination("weather-next","Siguiente fenómeno",21))
        list.addView(text("Ciclón, lluvia, tornados y actividad volcánica.",13f,secondary).apply {
            setPadding(dp(8),dp(5),dp(8),dp(10))
        })
        section("Tierra · mapas de 2024")
        choices(Destination("cloud-days","Nubes MODIS · 20 al 23 de marzo",26))
        list.addView(text("Cuatro días interpolados. Se detiene al final. Repite para salir.",13f,secondary).apply {
            setPadding(dp(8),dp(5),dp(8),dp(10))
        })
        choices(Destination("vegetation","Vegetación MODIS",24,1f),
            Destination("fauna","Registros de fauna",24,2f))
        list.addView(text("Verde indica vegetación. Ámbar indica más registros en GBIF, sin estimar poblaciones. Repite para ocultar.",13f,secondary).apply {
            setPadding(dp(8),dp(5),dp(8),dp(10))
        })
        weatherMaps()
    }
}
