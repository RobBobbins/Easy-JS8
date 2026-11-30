package com.js8call.example.js8ui

import android.annotation.SuppressLint
import android.content.Context
import android.content.SharedPreferences
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.widget.LinearLayout
import androidx.core.widget.NestedScrollView
import com.js8call.example.R
import kotlin.math.roundToInt

/**
 * The line between two windows is its handle (Rob, 2026-10-22: "not corners, the line"): a touch
 * strip [STRIP_DP] wide along the whole line, a thin bar drawn in the gap. A one-finger drag on it
 * reports the finger's movement in screen px; [onEnd] when the finger lifts.
 * [sideways] = an upright line, dragged left / right; otherwise a level line, dragged up / down.
 */
@SuppressLint("ViewConstructor", "ClickableViewAccessibility")
class Js8LineHandle(context: Context, private val sideways: Boolean, private val barPx: Float) : View(context) {
    var onMove: (Float) -> Unit = {}
    var onEnd: () -> Unit = {}
    /** A press this returns true for goes to the view under the strip. */
    var passTouch: (MotionEvent) -> Boolean = { false }
    /** Middle of the bar across the strip, px; null = the strip's middle. */
    var barCentrePx: Float? = null
    /** Upright line: no bar over this many px at its top (PC waterfall line under the gear tab). */
    var skipTopPx = 0f
    private val bar = Paint().apply { color = Color.parseColor("#8A8A8A") }
    private var last = 0f

    init {
        // Above its neighbours, so a touch in the strip reaches the handle first
        translationZ = 1f
        setOnTouchListener { _, ev ->
            if (ev.actionMasked == MotionEvent.ACTION_DOWN && passTouch(ev)) return@setOnTouchListener false
            val pos = if (sideways) ev.rawX else ev.rawY
            when (ev.actionMasked) {
                MotionEvent.ACTION_DOWN -> {
                    last = pos
                    parent?.requestDisallowInterceptTouchEvent(true) // no page scroll / swipe meanwhile
                }
                // Whole pixels only, the rest kept for the next move: the upright sizes are whole pixels, and a slow
                // finger's moves under half a pixel each were rounded away (Rob, 2026-11-29: 16 px moved the line 2)
                MotionEvent.ACTION_MOVE -> (pos - last).toInt().takeIf { it != 0 }?.let { onMove(it.toFloat()); last += it }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> onEnd()
            }
            true
        }
    }

    override fun onDraw(canvas: Canvas) {
        if (!SHOW_BAR) return
        if (sideways) {
            val l = (width - barPx) / 2f
            canvas.drawRect(l, skipTopPx, l + barPx, height.toFloat(), bar)
        } else {
            val t = (barCentrePx ?: (height / 2f)) - barPx / 2f
            canvas.drawRect(0f, t, width.toFloat(), t + barPx, bar)
        }
    }

    companion object {
        const val STRIP_DP = 24f // Rob, 2026-10-31: 12 was hard to grab
        const val BAR_DP = 3f
        /** Rob, 2026-11-26: the grey bars invisible everywhere, to try; the strips still drag. true = bars back. */
        const val SHOW_BAR = false
    }
}

/**
 * Upright and Swipe: the lines between windows can be dragged (Rob, 2026-10-22, like PC mode).
 * Sizes are kept in the settings; Settings > View > Reset Window Sizes puts them back.
 */
object Js8LineDividers {
    // Upright (dp)
    private const val UP_CALL = "js8cfg_up_split_call"   // Call Activity width
    private const val UP_LISTS = "js8cfg_up_split_lists" // Band / Call Activity height
    private const val UP_TEXT = "js8cfg_up_split_text"   // Message Window height
    private const val UP_WF = "js8cfg_up_split_wf"       // waterfall height
    private const val UP_INBOX_LIST = "js8cfg_up_split_inbox_list"       // Message Inbox list height
    private const val UP_INBOX_MESSAGE = "js8cfg_up_split_inbox_message" // message box height
    private const val UP_INBOX_REPLY = "js8cfg_up_split_inbox_reply"     // reply box height
    // Swipe Activity screen (layout weights)
    private const val SW_BAND = "js8cfg_sw_split_band"
    private const val SW_MID = "js8cfg_sw_split_mid"
    private const val SW_CALL = "js8cfg_sw_split_call"
    private const val SW_TEXT = "js8cfg_sw_split_text"
    private const val SW_TYPING = "js8cfg_sw_split_typing"
    // Inbox: list | message + reply (layout weights). Swipe's Inbox page and the Message Inbox screen keep their own.
    private val SW_INBOX = InboxKeys("js8cfg_sw_split_inbox")
    private val IB_INBOX = InboxKeys("js8cfg_ib_split")

    private class InboxKeys(p: String) {
        val list = "${p}_list"; val right = "${p}_right"; val message = "${p}_message"; val reply = "${p}_reply"
        val all = listOf(list, right, message, reply)
    }

    private val KEYS = listOf(UP_CALL, UP_LISTS, UP_TEXT, UP_WF, UP_INBOX_LIST, UP_INBOX_MESSAGE, UP_INBOX_REPLY, SW_BAND, SW_MID, SW_CALL, SW_TEXT, SW_TYPING) +
        SW_INBOX.all + IB_INBOX.all

    /** Settings > View > Reset Window Sizes: upright and Swipe back to the layout's sizes. */
    fun reset(prefs: SharedPreferences) = prefs.edit().apply { KEYS.forEach { remove(it) } }.apply()

    /** Upright Call Activity width: 130 dp as in fragment_js8_main.xml until its line is dragged. */
    private const val UP_CALL_DEFAULT_DP = 130f
    fun uprightCallWidthPx(prefs: SharedPreferences, density: Float) =
        ((prefs.getFloat(UP_CALL, -1f).takeIf { it > 0 } ?: UP_CALL_DEFAULT_DP) * density).roundToInt()

    /** Upright page (fragment_js8_main): four lines. */
    fun setUpUpright(root: View, prefs: SharedPreferences) {
        setUpUprightInbox(root, prefs)
        val scroll = root.findViewById<NestedScrollView?>(R.id.js8_scroll) ?: return
        val page = scroll.getChildAt(0) as? LinearLayout ?: return
        val band = root.findViewById<View>(R.id.js8_band_activity)
        val call = root.findViewById<View>(R.id.js8_call_activity)
        val lists = band.parent as LinearLayout
        val text = root.findViewById<View>(R.id.js8_message_window)
        val typing = root.findViewById<View>(R.id.js8_typing_box)
        val wf = childOf(page, root.findViewById(R.id.js8_waterfall)) ?: return
        val d = root.resources.displayMetrics.density
        fun px(dp: Float) = dp * d

        // Saved sizes
        prefs.getFloat(UP_CALL, -1f).takeIf { it > 0 }?.let { setWidth(call, px(it).roundToInt()) }
        prefs.getFloat(UP_LISTS, -1f).takeIf { it > 0 }?.let { setHeight(lists, px(it).roundToInt()) }
        prefs.getFloat(UP_TEXT, -1f).takeIf { it > 0 }?.let { setHeight(text, px(it).roundToInt()) }
        prefs.getFloat(UP_WF, -1f).takeIf { it > 0 }?.let { setHeight(wf, px(it).roundToInt()) }

        // Band | Call: sideways, Call Activity's width (its left edge follows the finger)
        insertBetween(lists, band, call, sideways = true) { dx ->
            val w = (wNow(call) - dx).coerceIn(px(70f), lists.width - px(100f))
            setWidth(call, w.roundToInt())
        }.onEnd = { prefs.edit().putFloat(UP_CALL, wNow(call) / d).apply() }
        // Under the lists: their height
        insertBetween(page, lists, text, sideways = false) { dy ->
            setHeight(lists, (hNow(lists) + dy).coerceIn(px(80f), px(1200f)).roundToInt())
        }.onEnd = { prefs.edit().putFloat(UP_LISTS, hNow(lists) / d).apply() }
        // Under the Message Window: its height
        insertBetween(page, text, typing, sideways = false) { dy ->
            setHeight(text, (hNow(text) + dy).coerceIn(px(40f), px(1200f)).roundToInt())
        }.onEnd = { prefs.edit().putFloat(UP_TEXT, hNow(text) / d).apply() }
        // Above the waterfall: its top edge follows the finger, the page scrolls so its bottom stays put
        val above = page.getChildAt(page.indexOfChild(wf) - 1)
        insertBetween(page, above, wf, sideways = false) { dy ->
            val h = (hNow(wf) - dy).coerceIn(px(80f), px(1200f)).roundToInt()
            val change = h - hNow(wf)
            setHeight(wf, h)
            scroll.scrollBy(0, change)
        }.onEnd = { prefs.edit().putFloat(UP_WF, hNow(wf) / d).apply() }
    }

    /**
     * Upright Message Inbox (js8_inbox, Rob 2026-11-24): a line under the list, the message box and the reply row;
     * each sets the height of the window above it, 40 dp at least, and the page below moves.
     */
    private fun setUpUprightInbox(root: View, prefs: SharedPreferences) {
        val list = root.findViewById<View?>(R.id.js8_inbox_table) ?: return
        val message = root.findViewById<View?>(R.id.js8_inbox_message) ?: return
        // The reply box and its Send button share one row (Rob, 2026-11-26): the row's height is the reply's
        val reply = root.findViewById<View?>(R.id.js8_inbox_reply_row) ?: return
        val end = root.findViewById<View?>(R.id.js8_inbox_end) ?: return  // below the reply row: its line's other side
        val col = list.parent as? LinearLayout ?: return
        if (listOf(message, reply, end).any { it.parent !== col }) return
        val d = root.resources.displayMetrics.density
        fun px(dp: Float) = dp * d
        listOf(list to UP_INBOX_LIST, message to UP_INBOX_MESSAGE, reply to UP_INBOX_REPLY).forEach { (v, key) ->
            prefs.getFloat(key, -1f).takeIf { it > 0 }?.let { setHeight(v, px(it).roundToInt()) }
        }
        listOf(Triple(list, message, UP_INBOX_LIST), Triple(message, reply, UP_INBOX_MESSAGE),
            Triple(reply, end, UP_INBOX_REPLY)).forEach { (above, below, key) ->
            insertBetween(col, above, below, sideways = false) { dy ->
                setHeight(above, (hNow(above) + dy).coerceIn(px(40f), px(1200f)).roundToInt())
            }.onEnd = { prefs.edit().putFloat(key, hNow(above) / d).apply() }
        }
    }

    /** Swipe Activity screen (fragment_js8_swipe): three lines, Band | middle | Call and Message Window / Typing Box. */
    fun setUpSwipe(root: View, prefs: SharedPreferences) {
        setUpInbox(root, prefs, SW_INBOX)
        val band = root.findViewById<View>(R.id.js8_band_activity)
        val call = root.findViewById<View>(R.id.js8_call_activity)
        val text = root.findViewById<View>(R.id.js8_message_window)
        val typing = root.findViewById<View>(R.id.js8_typing_box)
        val row = band.parent as? LinearLayout ?: return
        val mid = text.parent as? LinearLayout ?: return
        if (row.indexOfChild(mid) < 0) return

        prefs.getFloat(SW_BAND, -1f).takeIf { it > 0 }?.let { setWeight(band, it) }
        prefs.getFloat(SW_MID, -1f).takeIf { it > 0 }?.let { setWeight(mid, it) }
        prefs.getFloat(SW_CALL, -1f).takeIf { it > 0 }?.let { setWeight(call, it) }
        prefs.getFloat(SW_TEXT, -1f).takeIf { it > 0 }?.let { setWeight(text, it) }
        prefs.getFloat(SW_TYPING, -1f).takeIf { it > 0 }?.let { setWeight(typing, it) }
        val d = root.resources.displayMetrics.density
        fun saveRow() = prefs.edit().putFloat(SW_BAND, weight(band)).putFloat(SW_MID, weight(mid))
            .putFloat(SW_CALL, weight(call)).apply()

        insertBetween(row, band, mid, sideways = true) { dx -> trade(band, mid, dx, 0, d) }.onEnd = { saveRow() }
        insertBetween(row, mid, call, sideways = true) { dx -> trade(mid, call, dx, 0, d) }.onEnd = { saveRow() }
        insertBetween(mid, text, typing, sideways = false) { dy -> trade(text, typing, dy, 1, d) }.onEnd = {
            prefs.edit().putFloat(SW_TEXT, weight(text)).putFloat(SW_TYPING, weight(typing)).apply()
        }
    }

    /** Message Inbox screen (fragment_js8_inbox: PC View > Inbox, FT8Call, Call Activity's inbox for one call). */
    fun setUpInboxScreen(root: View, prefs: SharedPreferences) = setUpInbox(root, prefs, IB_INBOX)

    /**
     * Inbox, Swipe's Inbox page and the Message Inbox screen (Rob, 2026-11-24): a line between the list and the
     * message + reply column, and one between the message and the reply.
     */
    private fun setUpInbox(root: View, prefs: SharedPreferences, k: InboxKeys) {
        val list = root.findViewById<View?>(R.id.js8_inbox_table) ?: return
        val message = root.findViewById<View?>(R.id.js8_inbox_message) ?: return
        val reply = root.findViewById<View?>(R.id.js8_inbox_reply_row) ?: return
        val row = list.parent as? LinearLayout ?: return
        val right = message.parent as? LinearLayout ?: return
        if (row.indexOfChild(right) < 0 || right.indexOfChild(reply) < 0) return
        prefs.getFloat(k.list, -1f).takeIf { it > 0 }?.let { setWeight(list, it) }
        prefs.getFloat(k.right, -1f).takeIf { it > 0 }?.let { setWeight(right, it) }
        prefs.getFloat(k.message, -1f).takeIf { it > 0 }?.let { setWeight(message, it) }
        prefs.getFloat(k.reply, -1f).takeIf { it > 0 }?.let { setWeight(reply, it) }
        val d = root.resources.displayMetrics.density
        insertBetween(row, list, right, sideways = true) { dx -> trade(list, right, dx, 0, d) }.onEnd = {
            prefs.edit().putFloat(k.list, weight(list)).putFloat(k.right, weight(right)).apply()
        }
        insertBetween(right, message, reply, sideways = false) { dy -> trade(message, reply, dy, 1, d) }.onEnd = {
            prefs.edit().putFloat(k.message, weight(message)).putFloat(k.reply, weight(reply)).apply()
        }
    }

    /** Size moves from one side of the line to the other (weights are shares of the row); 60 dp at least each. */
    private fun trade(a: View, b: View, deltaPx: Float, along: Int, d: Float) {
        val total = weight(a) + weight(b)
        val size = (if (along == 0) a.width + b.width else a.height + b.height).toFloat()
        if (size <= 0f) return
        val min = 60f * d
        val aSize = ((if (along == 0) a.width else a.height) + deltaPx).coerceIn(min, size - min)
        setWeight(a, total * aSize / size)
        setWeight(b, total - weight(a))
    }

    /**
     * Puts a handle in the gap between [a] and [b] (children of [parent], [b] right after [a]):
     * the strip is centred on the gap and overlaps both windows, which keep their places.
     */
    private fun insertBetween(parent: LinearLayout, a: View, b: View, sideways: Boolean, onMove: (Float) -> Unit): Js8LineHandle {
        val d = parent.resources.displayMetrics.density
        val strip = (Js8LineHandle.STRIP_DP * d).roundToInt()
        val blp = b.layoutParams as LinearLayout.LayoutParams
        val gap = if (sideways) blp.marginStart else blp.topMargin
        val handle = Js8LineHandle(parent.context, sideways, minOf(Js8LineHandle.BAR_DP * d, gap.toFloat().coerceAtLeast(1f)))
        handle.onMove = onMove
        val before = (strip - gap) / 2          // strip reaches this far into a
        val after = strip - gap - before        // and this far into b
        val lp = if (sideways) LinearLayout.LayoutParams(strip, ViewGroup.LayoutParams.MATCH_PARENT).apply { marginStart = -before }
            else LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, strip).apply { topMargin = -before }
        lp.weight = 0f
        parent.addView(handle, parent.indexOfChild(b), lp)
        if (sideways) { blp.marginStart = -after; blp.leftMargin = -after } else blp.topMargin = -after
        b.layoutParams = blp
        return handle
    }

    private fun childOf(page: ViewGroup, v: View?): View? {
        var cur: View? = v
        while (cur != null && cur.parent !== page) cur = cur.parent as? View
        return cur
    }

    /** A window's size as last set, not as last laid out: a drag's last moves and its end can come before the
     *  next layout, and the laid-out size then lags the finger (Rob, 2026-11-29: a size came back 4 px off). */
    private fun wNow(v: View) = v.layoutParams.width.takeIf { it > 0 } ?: v.width
    private fun hNow(v: View) = v.layoutParams.height.takeIf { it > 0 } ?: v.height
    private fun setWidth(v: View, w: Int) { v.layoutParams = v.layoutParams.apply { width = w } }
    private fun setHeight(v: View, h: Int) { v.layoutParams = v.layoutParams.apply { height = h } }
    private fun weight(v: View) = (v.layoutParams as LinearLayout.LayoutParams).weight
    private fun setWeight(v: View, w: Float) { v.layoutParams = (v.layoutParams as LinearLayout.LayoutParams).apply { weight = w } }
}
