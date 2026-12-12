package com.goosemod;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.CompoundButton;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;

public class MenuService {
    static {
        System.loadLibrary("GooseModMenu");
    }

    public static native void nativeSetToggle(int id, boolean enabled);
    public static native void nativeSetSpeed(float speed);
    public static native void nativeTriggerAction(int id);
    public static native void nativeSetCameraInput(float fwd, float right, float up, float yawDelta, float pitchDelta);

    private static boolean initialized = false;
    private static WindowManager windowManager;
    private static View floatingIcon;
    private static View menuPanel;
    private static View camPadPanel;

    public static void Start(final Activity activity) {
        if (initialized || activity == null) return;

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && !Settings.canDrawOverlays(activity)) {
            Intent intent = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                    Uri.parse("package:" + activity.getPackageName()));
            activity.startActivityForResult(intent, 1234);
            return;
        }

        initialized = true;
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                initUI(activity);
            }
        });
    }

    private static int overlayType() {
        return Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;
    }

    private static void initUI(Context ctx) {
        windowManager = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);

        // 1. Floating Icon Button
        TextView icon = new TextView(ctx);
        icon.setText("GOOSE");
        icon.setTextColor(Color.WHITE);
        icon.setTextSize(12);
        icon.setGravity(Gravity.CENTER);
        icon.setPadding(24, 16, 24, 16);
        GradientDrawable iconBg = new GradientDrawable();
        iconBg.setColor(Color.parseColor("#E65100"));
        iconBg.setCornerRadius(40);
        iconBg.setStroke(3, Color.WHITE);
        icon.setBackground(iconBg);
        floatingIcon = icon;

        final WindowManager.LayoutParams iconParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                overlayType(),
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT
        );
        iconParams.gravity = Gravity.TOP | Gravity.START;
        iconParams.x = 30;
        iconParams.y = 120;

        icon.setOnTouchListener(new View.OnTouchListener() {
            private int initX, initY;
            private float touchX, touchY;
            private long downTime;
            @Override
            public boolean onTouch(View v, MotionEvent e) {
                switch (e.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        initX = iconParams.x;
                        initY = iconParams.y;
                        touchX = e.getRawX();
                        touchY = e.getRawY();
                        downTime = System.currentTimeMillis();
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        iconParams.x = initX + (int) (e.getRawX() - touchX);
                        iconParams.y = initY + (int) (e.getRawY() - touchY);
                        windowManager.updateViewLayout(floatingIcon, iconParams);
                        return true;
                    case MotionEvent.ACTION_UP:
                        if (System.currentTimeMillis() - downTime < 200) {
                            menuPanel.setVisibility(menuPanel.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
                        }
                        return true;
                }
                return false;
            }
        });

        // 2. Main Mod Menu Panel
        LinearLayout root = new LinearLayout(ctx);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(28, 24, 28, 24);
        GradientDrawable panelBg = new GradientDrawable();
        panelBg.setColor(Color.parseColor("#E61A1A2E"));
        panelBg.setCornerRadius(24);
        panelBg.setStroke(3, Color.parseColor("#FF9800"));
        root.setBackground(panelBg);

        TextView title = new TextView(ctx);
        title.setText("Untitled Goose Mod Menu");
        title.setTextColor(Color.parseColor("#FFB74D"));
        title.setTextSize(16);
        title.setPadding(0, 0, 0, 14);
        root.addView(title);

        ScrollView scroll = new ScrollView(ctx);
        LinearLayout list = new LinearLayout(ctx);
        list.setOrientation(LinearLayout.VERTICAL);
        scroll.addView(list);
        root.addView(scroll, new LinearLayout.LayoutParams(620, 680));

        addSwitch(ctx, list, "Imune a Xo! (Sem soltar itens)", 1, false);
        addSwitch(ctx, list, "Passos Silenciosos", 2, false);
        addSwitch(ctx, list, "Camera Livre 1.0 (Sem mover ganso)", 3, true);
        addSwitch(ctx, list, "Camera Livre 2.0 (Noclip + Atravessar tudo)", 4, true);

        // Speed slider
        final TextView speedLabel = new TextView(ctx);
        speedLabel.setText("Velocidade do Jogo: 1.0x");
        speedLabel.setTextColor(Color.WHITE);
        speedLabel.setPadding(0, 14, 0, 4);
        list.addView(speedLabel);

        SeekBar speedBar = new SeekBar(ctx);
        speedBar.setMax(40); // 0.2x to 4.2x
        speedBar.setProgress(8); // 1.0x
        speedBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar sb, int p, boolean fromUser) {
                float spd = 0.2f + (p * 0.1f);
                speedLabel.setText(String.format("Velocidade do Jogo: %.1fx", spd));
                nativeSetSpeed(spd);
            }
            @Override public void onStartTrackingTouch(SeekBar sb) {}
            @Override public void onStopTrackingTouch(SeekBar sb) {}
        });
        list.addView(speedBar);

        addButton(ctx, list, "Ativar Debug HUD Mobile", 1);
        addButton(ctx, list, "Grasnido Global (Honk)", 2);
        addButton(ctx, list, "Modo Rapture (CheatManager)", 3);
        addButton(ctx, list, "Desbloquear Todas as Tarefas", 4);
        addButton(ctx, list, "Teleportar Ganso para Camera", 5);

        Button closeBtn = new Button(ctx);
        closeBtn.setText("Minimizar Menu");
        closeBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { menuPanel.setVisibility(View.GONE); }
        });
        root.addView(closeBtn);

        menuPanel = root;
        menuPanel.setVisibility(View.GONE);

        WindowManager.LayoutParams menuParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                overlayType(),
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT
        );
        menuParams.gravity = Gravity.CENTER;

        // 3. FreeCam D-Pad Overlay (shown when FreeCam 1.0 or 2.0 is active)
        camPadPanel = buildCamPad(ctx);
        camPadPanel.setVisibility(View.GONE);
        WindowManager.LayoutParams padParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                overlayType(),
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT
        );
        padParams.gravity = Gravity.BOTTOM | Gravity.END;
        padParams.x = 30;
        padParams.y = 40;

        windowManager.addView(menuPanel, menuParams);
        windowManager.addView(camPadPanel, padParams);
        windowManager.addView(floatingIcon, iconParams);
    }

    private static void addSwitch(Context ctx, LinearLayout parent, String label, final int id, final boolean showCamPad) {
        Switch sw = new Switch(ctx);
        sw.setText(label);
        sw.setTextColor(Color.WHITE);
        sw.setPadding(0, 10, 0, 10);
        sw.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton btn, boolean checked) {
                nativeSetToggle(id, checked);
                if (showCamPad && camPadPanel != null) {
                    camPadPanel.setVisibility(checked ? View.VISIBLE : View.GONE);
                }
            }
        });
        parent.addView(sw);
    }

    private static void addButton(Context ctx, LinearLayout parent, String label, final int actionId) {
        Button btn = new Button(ctx);
        btn.setText(label);
        btn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeTriggerAction(actionId);
            }
        });
        parent.addView(btn);
    }

    private static View buildCamPad(Context ctx) {
        LinearLayout pad = new LinearLayout(ctx);
        pad.setOrientation(LinearLayout.VERTICAL);
        pad.setPadding(12, 12, 12, 12);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#B0111111"));
        bg.setCornerRadius(16);
        pad.setBackground(bg);

        LinearLayout row1 = new LinearLayout(ctx);
        row1.addView(camMoveBtn(ctx, "Frente", 1, 0, 0, 0, 0));
        row1.addView(camMoveBtn(ctx, "Sobe", 0, 0, 1, 0, 0));
        row1.addView(camMoveBtn(ctx, "Girar E", 0, 0, 0, -8, 0));
        pad.addView(row1);

        LinearLayout row2 = new LinearLayout(ctx);
        row2.addView(camMoveBtn(ctx, "Esq", 0, -1, 0, 0, 0));
        row2.addView(camMoveBtn(ctx, "Tras", -1, 0, 0, 0, 0));
        row2.addView(camMoveBtn(ctx, "Dir", 0, 1, 0, 0, 0));
        pad.addView(row2);

        LinearLayout row3 = new LinearLayout(ctx);
        row3.addView(camMoveBtn(ctx, "Desce", 0, 0, -1, 0, 0));
        row3.addView(camMoveBtn(ctx, "Girar D", 0, 0, 0, 8, 0));
        row3.addView(camMoveBtn(ctx, "Olhar C/B", 0, 0, 0, 0, -5));
        pad.addView(row3);

        return pad;
    }

    private static Button camMoveBtn(Context ctx, String text, final float f, final float r, final float u, final float yaw, final float pitch) {
        Button b = new Button(ctx);
        b.setText(text);
        b.setTextSize(10);
        b.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View v, MotionEvent e) {
                if (e.getAction() == MotionEvent.ACTION_DOWN) {
                    nativeSetCameraInput(f, r, u, yaw, pitch);
                } else if (e.getAction() == MotionEvent.ACTION_UP || e.getAction() == MotionEvent.ACTION_CANCEL) {
                    nativeSetCameraInput(0, 0, 0, 0, 0);
                }
                return false;
            }
        });
        return b;
    }
}
