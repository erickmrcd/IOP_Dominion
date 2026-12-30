package es.iop.dominion.control

import android.content.Context
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Rect
import android.graphics.RectF
import android.view.View

internal class IberianWordmarkView(context: Context) : View(context) {
    private val image = BitmapFactory.decodeResource(resources, R.drawable.iberian_ops)
    private val crop = Rect(50, 260, 590, 380)
    private val destination = RectF()
    private val paint = Paint(Paint.FILTER_BITMAP_FLAG)

    init {
        contentDescription = "Iberian Ops Project"
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_YES
        setBackgroundResource(R.color.field_plaque)
    }

    override fun onSizeChanged(width: Int, height: Int, oldWidth: Int, oldHeight: Int) {
        val scale = minOf(width.toFloat() / crop.width(), height.toFloat() / crop.height())
        val x = (width - crop.width() * scale) / 2f
        val y = (height - crop.height() * scale) / 2f
        destination.set(x, y, width - x, height - y)
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        canvas.drawBitmap(image, crop, destination, paint)
    }
}
