package dev.clawz.android;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import android.text.Editable;
import android.text.TextWatcher;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.WeakHashMap;

/** Touch-friendly menu shell. Gameplay toggles remain locked until Android engine adapters are verified. */
public final class ClawzOverlay {
    private static final int PURPLE = Color.rgb(164, 126, 255);
    private static final String[] CATEGORIES = {"HUD", "Render", "Movement", "Player", "World", "Misc"};
    private static final Map<Activity, ClawzOverlay> INSTANCES = new WeakHashMap<>();

    private final Activity activity;
    private final float density;
    private final List<Feature> features = new ArrayList<>();
    private FrameLayout root;
    private FrameLayout panelLayer;
    private TextView bubble;
    private LinearLayout tabs;
    private LinearLayout moduleList;
    private EditText search;
    private TextView countLabel;
    private String selectedCategory = "HUD";
    private boolean attached;
    private boolean menuOpen;

    private static final class Feature {
        final String name;
        final String category;
        final String note;
        Feature(String name, String category, String note) {
            this.name = name; this.category = category; this.note = note;
        }
    }

    private ClawzOverlay(Activity activity) {
        this.activity = activity;
        density = activity.getResources().getDisplayMetrics().density;
        ClawzBridge.initialize(activity);
        int count = ClawzBridge.featureCount();
        for (int i = 0; i < count; i++) {
            features.add(new Feature(ClawzBridge.featureName(i),
                    ClawzBridge.featureCategory(i), ClawzBridge.featureNote(i)));
        }
    }

    public static void attach(Activity activity) {
        if (activity == null || activity.isFinishing()) return;
        activity.runOnUiThread(() -> {
            synchronized (INSTANCES) {
                ClawzOverlay old = INSTANCES.get(activity);
                if (old != null && old.attached) return;
                ClawzOverlay overlay = new ClawzOverlay(activity);
                INSTANCES.put(activity, overlay);
                overlay.install();
            }
        });
    }

    public static void detach(Activity activity) {
        if (activity == null) return;
        activity.runOnUiThread(() -> {
            ClawzOverlay overlay;
            synchronized (INSTANCES) { overlay = INSTANCES.remove(activity); }
            if (overlay != null) overlay.remove();
        });
    }

    /** Host Activities should call this before forwarding key events to the game. */
    public static boolean handleKey(Activity activity, int keyCode, int action, boolean repeat) {
        ClawzOverlay overlay;
        synchronized (INSTANCES) { overlay = INSTANCES.get(activity); }
        if (overlay == null || action != KeyEvent.ACTION_DOWN || repeat) return false;
        if (keyCode == KeyEvent.KEYCODE_F9) { overlay.toggleMenu(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BACK && overlay.menuOpen) {
            overlay.closeMenu(); return true;
        }
        return false;
    }

    private int dp(float value) { return Math.round(value * density); }

    private GradientDrawable rounded(int color, int radiusDp) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(color);
        drawable.setCornerRadius(dp(radiusDp));
        return drawable;
    }

    private TextView label(String value, int size, int color, boolean bold) {
        TextView view = new TextView(activity);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(color);
        if (bold) view.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return view;
    }

    private LinearLayout column() {
        LinearLayout layout = new LinearLayout(activity);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }

    private void install() {
        View content = activity.findViewById(android.R.id.content);
        if (!(content instanceof ViewGroup)) return;
        root = new FrameLayout(activity);
        root.setClipChildren(false);
        ((ViewGroup) content).addView(root, new ViewGroup.LayoutParams(-1, -1));

        bubble = label("C", 20, Color.WHITE, true);
        bubble.setGravity(Gravity.CENTER);
        bubble.setElevation(dp(10));
        bubble.setBackground(rounded(PURPLE, 28));
        bubble.setContentDescription("Open Clawz menu");
        bubble.setOnClickListener(v -> openMenu());
        FrameLayout.LayoutParams bubbleParams = new FrameLayout.LayoutParams(
                dp(54), dp(54), Gravity.BOTTOM | Gravity.END);
        bubbleParams.setMargins(dp(14), dp(14), dp(22), dp(24));
        root.addView(bubble, bubbleParams);

        panelLayer = new FrameLayout(activity);
        panelLayer.setBackgroundColor(0xB8000000);
        panelLayer.setClickable(true);
        panelLayer.setVisibility(View.GONE);
        panelLayer.setOnClickListener(v -> closeMenu());
        root.addView(panelLayer, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout card = column();
        card.setPadding(dp(14), dp(13), dp(14), dp(12));
        card.setBackground(rounded(Color.rgb(14, 16, 24), 18));
        card.setElevation(dp(16));
        card.setOnClickListener(v -> { });
        int width = activity.getResources().getDisplayMetrics().widthPixels;
        int height = activity.getResources().getDisplayMetrics().heightPixels;
        int cardWidth = Math.min(dp(width > height ? 980 : 620), width - dp(24));
        int cardHeight = (int) (height * (width > height ? 0.88f : 0.82f));
        panelLayer.addView(card, new FrameLayout.LayoutParams(cardWidth, cardHeight, Gravity.CENTER));

        LinearLayout header = new LinearLayout(activity);
        header.setGravity(Gravity.CENTER_VERTICAL);
        TextView logo = label("✦", 22, Color.WHITE, true);
        logo.setGravity(Gravity.CENTER);
        logo.setBackground(rounded(PURPLE, 10));
        header.addView(logo, new LinearLayout.LayoutParams(dp(40), dp(40)));
        LinearLayout title = column();
        title.setPadding(dp(10), 0, 0, 0);
        title.addView(label("Clawz", 19, Color.WHITE, true));
        title.addView(label("ANDROID PORT  ·  2.2.2", 9, 0xFF9B9EB0, true));
        header.addView(title, new LinearLayout.LayoutParams(0, -2, 1));
        TextView close = label("×", 26, Color.WHITE, false);
        close.setGravity(Gravity.CENTER);
        close.setOnClickListener(v -> closeMenu());
        header.addView(close, new LinearLayout.LayoutParams(dp(40), dp(40)));
        card.addView(header);

        TextView warning = label("ANDROID ENGINE ADAPTER PENDING  ·  GAMEPLAY MODULES LOCKED",
                10, 0xFFFFD99A, true);
        warning.setPadding(dp(10), dp(10), dp(10), dp(10));
        warning.setBackground(rounded(0xFF302719, 8));
        LinearLayout.LayoutParams warningParams = new LinearLayout.LayoutParams(-1, -2);
        warningParams.topMargin = dp(10);
        card.addView(warning, warningParams);

        ScrollView tabScroll = new ScrollView(activity);
        tabScroll.setHorizontalScrollBarEnabled(false);
        tabScroll.setVerticalScrollBarEnabled(false);
        tabs = new LinearLayout(activity);
        tabs.setOrientation(LinearLayout.HORIZONTAL);
        tabScroll.addView(tabs, new ScrollView.LayoutParams(-2, -2));
        LinearLayout.LayoutParams tabParams = new LinearLayout.LayoutParams(-1, -2);
        tabParams.topMargin = dp(10);
        card.addView(tabScroll, tabParams);

        search = new EditText(activity);
        search.setSingleLine(true);
        search.setTextSize(13);
        search.setTextColor(Color.WHITE);
        search.setHintTextColor(0xFF9B9EB0);
        search.setHint("Search modules");
        search.setPadding(dp(12), 0, dp(12), 0);
        search.setBackground(rounded(0xFF202331, 9));
        LinearLayout.LayoutParams searchParams = new LinearLayout.LayoutParams(-1, dp(42));
        searchParams.topMargin = dp(8);
        card.addView(search, searchParams);

        ScrollView moduleScroll = new ScrollView(activity);
        moduleScroll.setVerticalScrollBarEnabled(false);
        moduleList = column();
        moduleScroll.addView(moduleList, new ScrollView.LayoutParams(-1, -2));
        card.addView(moduleScroll, new LinearLayout.LayoutParams(-1, 0, 1));

        countLabel = label("", 10, 0xFF9B9EB0, false);
        LinearLayout.LayoutParams countParams = new LinearLayout.LayoutParams(-1, -2);
        countParams.topMargin = dp(8);
        card.addView(countLabel, countParams);

        search.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) { }
            @Override public void onTextChanged(CharSequence s, int start, int before, int count) { renderModules(); }
            @Override public void afterTextChanged(Editable s) { }
        });

        updateTabs();
        renderModules();
        attached = true;
    }

    private void updateTabs() {
        tabs.removeAllViews();
        for (String name : CATEGORIES) {
            TextView tab = label(name, 11, name.equals(selectedCategory) ? Color.WHITE : 0xFF9B9EB0, true);
            tab.setGravity(Gravity.CENTER);
            tab.setPadding(dp(13), dp(9), dp(13), dp(9));
            tab.setBackground(rounded(name.equals(selectedCategory) ? 0xFF5A42A2 : 0xFF292C3B, 9));
            LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-2, -2);
            params.rightMargin = dp(6);
            tab.setOnClickListener(v -> {
                selectedCategory = name;
                updateTabs();
                renderModules();
            });
            tabs.addView(tab, params);
        }
    }

    private void renderModules() {
        if (moduleList == null) return;
        moduleList.removeAllViews();
        String query = search.getText().toString().trim().toLowerCase(Locale.ROOT);
        int shown = 0;
        int total = 0;
        for (Feature feature : features) {
            if (!selectedCategory.equals(feature.category)) continue;
            total++;
            if (!query.isEmpty() && !feature.name.toLowerCase(Locale.ROOT).contains(query)) continue;
            LinearLayout row = column();
            row.setPadding(dp(11), dp(10), dp(11), dp(10));
            row.setBackground(rounded(0xFF1D202C, 10));
            row.addView(label(feature.name, 13, Color.WHITE, true));
            TextView state = label("ENGINE PENDING  ·  " + feature.category, 9, 0xFFFFD99A, true);
            LinearLayout.LayoutParams stateParams = new LinearLayout.LayoutParams(-2, -2);
            stateParams.topMargin = dp(5);
            row.addView(state, stateParams);
            row.setOnClickListener(v -> Toast.makeText(activity,
                    feature.name + ": " + feature.note, Toast.LENGTH_LONG).show());
            LinearLayout.LayoutParams rowParams = new LinearLayout.LayoutParams(-1, -2);
            rowParams.bottomMargin = dp(7);
            moduleList.addView(row, rowParams);
            shown++;
        }
        if (shown == 0) moduleList.addView(label("No matching modules.", 12, 0xFF9B9EB0, false));
        countLabel.setText(shown + " shown · " + total + " modules in " + selectedCategory +
                " · all gameplay controls locked");
    }

    private void openMenu() {
        if (!attached || menuOpen) return;
        menuOpen = true;
        panelLayer.setVisibility(View.VISIBLE);
        bubble.setVisibility(View.GONE);
        ClawzBridge.setMenuOpen(true);
    }

    private void closeMenu() {
        if (!attached || !menuOpen) return;
        menuOpen = false;
        panelLayer.setVisibility(View.GONE);
        bubble.setVisibility(View.VISIBLE);
        ClawzBridge.setMenuOpen(false);
    }

    private void toggleMenu() {
        if (menuOpen) closeMenu(); else openMenu();
    }

    private void remove() {
        if (!attached) return;
        if (root != null && root.getParent() instanceof ViewGroup) {
            ((ViewGroup) root.getParent()).removeView(root);
        }
        attached = false;
        menuOpen = false;
        ClawzBridge.shutdown();
    }
}
