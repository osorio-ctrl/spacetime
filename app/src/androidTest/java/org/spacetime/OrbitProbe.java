package org.spacetime;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Rect;
import android.os.Bundle;
import android.os.Looper;
import android.widget.Checkable;
import android.widget.EditText;
import android.widget.ListView;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;
import java.io.FileOutputStream;
import java.io.BufferedReader;
import java.io.InputStreamReader;

/** On-device smoke test. All synthetic input is local to this app's window. */
public final class OrbitProbe extends Instrumentation {
    private Activity activity;
    private long start;
    private boolean update, formation, impact, evolution, gas, menu, terrain, archive, land, nebulae;
    private boolean extendedNebulae, handOnly;
    private boolean skies, quickSkies, evening;
    private boolean city, living, atlas, characters, fashion, paper, luna;
    private float pointerY=.5f;
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        luna = args != null && "yes".equals(args.getString("luna"));
        paper = args != null && "yes".equals(args.getString("paper"));
        characters = args != null && "yes".equals(args.getString("characters"));
        fashion = args != null && "yes".equals(args.getString("fashion"));
        atlas = args != null && "yes".equals(args.getString("atlas"));
        city = args != null && "yes".equals(args.getString("city"));
        living = args != null && "yes".equals(args.getString("living"));
        evening = args != null && "yes".equals(args.getString("evening"));
        String skyMode = args == null ? null : args.getString("skies");
        quickSkies = "quick".equals(skyMode);
        skies = quickSkies || "yes".equals(skyMode);
        String nebulaMode = args == null ? null : args.getString("nebulae");
        extendedNebulae = "extended".equals(nebulaMode);
        handOnly = "hand".equals(nebulaMode);
        nebulae = handOnly || extendedNebulae || "yes".equals(nebulaMode);
        land = args != null && "yes".equals(args.getString("land"));
        archive = args != null && "yes".equals(args.getString("archive"));
        terrain = args != null && "yes".equals(args.getString("terrain"));
        menu = args != null && "yes".equals(args.getString("menu"));
        gas = args != null && "yes".equals(args.getString("gas"));
        evolution = args != null && "yes".equals(args.getString("evolution"));
        formation = args != null && "yes".equals(args.getString("formation"));
        impact = args != null && "yes".equals(args.getString("impact"));
        update = args != null && "yes".equals(args.getString("update"));
        start();
    }

    private void event(int n, int action, float center, float span) {
        Runnable dispatch = () -> {
            View view = activity.getWindow().getDecorView();
            MotionEvent.PointerProperties[] props = new MotionEvent.PointerProperties[n];
            MotionEvent.PointerCoords[] pts = new MotionEvent.PointerCoords[n];
            for (int i=0; i<n; ++i) {
                props[i] = new MotionEvent.PointerProperties();
                props[i].id = i;
                props[i].toolType = MotionEvent.TOOL_TYPE_FINGER;
                pts[i] = new MotionEvent.PointerCoords();
                pts[i].x = view.getWidth()*(center + i*span);
                pts[i].y = view.getHeight()*pointerY;
                pts[i].size = .1f;
                pts[i].pressure = 1;
            }
            long now=SystemClock.uptimeMillis();
            if (action==MotionEvent.ACTION_DOWN) start=now;
            MotionEvent e=MotionEvent.obtain(start,now,action,n,props,pts,0,0,1,1,0,0,
                InputDevice.SOURCE_TOUCHSCREEN,0);
            try { activity.dispatchTouchEvent(e); } finally { e.recycle(); }
        };
        if (Looper.myLooper() == Looper.getMainLooper()) dispatch.run();
        else runOnMainSync(dispatch);
    }
    private void gesture(int n,float dx,float span,long pause) {
        event(1,MotionEvent.ACTION_DOWN,.4f,.15f);
        for(int i=1;i<n;i++)event(i+1,MotionEvent.ACTION_POINTER_DOWN|(i<<8),.4f,.15f);
        if(dx!=0||span!=.15f)event(n,MotionEvent.ACTION_MOVE,.4f+dx,span);
        if(pause>0)SystemClock.sleep(pause);
        for(int i=n-1;i>0;i--)event(i+1,MotionEvent.ACTION_POINTER_UP|(i<<8),.4f+dx,span);
        event(1,MotionEvent.ACTION_UP,.4f+dx,span);
    }
    private void fourFingerSwipe(float endY) {
        pointerY=.5f;
        event(1,MotionEvent.ACTION_DOWN,.2f,.18f);
        for(int i=1;i<4;i++) event(i+1,MotionEvent.ACTION_POINTER_DOWN|(i<<8),.2f,.18f);
        pointerY=endY;
        event(4,MotionEvent.ACTION_MOVE,.2f,.18f);
        for(int i=3;i>0;i--) event(i+1,MotionEvent.ACTION_POINTER_UP|(i<<8),.2f,.18f);
        event(1,MotionEvent.ACTION_UP,.2f,.18f);
        pointerY=.5f;
    }
    private void checkNightButton(boolean expected) {
        boolean[] valid = {false};
        runOnMainSync(() -> {
            View button = activity.getWindow().getDecorView().findViewWithTag("night-vision");
            int min = Math.round(48 * activity.getResources().getDisplayMetrics().density);
            valid[0] = button instanceof Checkable && button.isShown() && button.isClickable()
                && button.getWidth() >= min && button.getHeight() >= min
                && ((Checkable) button).isChecked() == expected;
        });
        if (!valid[0]) throw new IllegalStateException("Night vision button state, expected " + expected);
    }
    private void tapNightButton() {
        runOnMainSync(() -> {
            View decor = activity.getWindow().getDecorView();
            View button = decor.findViewWithTag("night-vision");
            int[] xy = new int[2];
            button.getLocationInWindow(xy);
            float cx = (xy[0] + button.getWidth() / 2f) / decor.getWidth();
            pointerY = (xy[1] + button.getHeight() / 2f) / decor.getHeight();
            event(1,MotionEvent.ACTION_DOWN,cx,.15f);
            event(1,MotionEvent.ACTION_UP,cx,.15f);
            pointerY = .5f;
        });
    }
    private void impactSequence() throws Exception {
        save("impact-initial",22000);
        checkNightButton(false);
        for (int scene=10; scene>=8; --scene) {
            gesture(3,.23f,.15f,0);
            save("impact-" + scene, scene==8 ? 1900 : 3200);
        }
        // Bracket contact under software emulation. Timing varies with the driver.
        save("impact-approach",4400);
        save("impact-contact",4200);
        save("impact-ejecta",10500);
        // Keep four-pointer down/up events within the tap window even under TCG.
        runOnMainSync(() -> gesture(4,0,.15f,0));
        save("impact-day",7000);
        tapNightButton();
        save("impact-night",14000);
        checkNightButton(true);
        tapNightButton();
        save("impact-restored",14000);
        checkNightButton(false);
    }
    private void expectMenu(boolean expected) {
        boolean[] shown = {false};
        runOnMainSync(() -> {
            View overlay = activity.getWindow().getDecorView().findViewWithTag("menu-overlay");
            shown[0] = overlay != null && overlay.isShown();
        });
        if (shown[0] != expected) throw new IllegalStateException("Expected menu visible=" + expected);
    }

    /** Exercise input routing and hit testing once, before using tagged actions. */
    private void tapMenu() {
        expectMenu(false);
        int[] xy = new int[2];
        boolean[] ready = {false};
        runOnMainSync(() -> {
            View button = activity.getWindow().getDecorView().findViewWithTag("scene-menu");
            int side = Math.round(48 * activity.getResources().getDisplayMetrics().density);
            if (button == null || !button.isShown() || !button.isClickable() || !button.hasWindowFocus()
                    || button.getWidth() < side || button.getHeight() < side) return;
            button.getLocationOnScreen(xy);
            xy[0] += button.getWidth()/2;
            xy[1] += button.getHeight()/2;
            ready[0] = true;
        });
        if (!ready[0]) throw new IllegalStateException("Menu hit target unavailable");
        long down = SystemClock.uptimeMillis();
        for (int action : new int[] { MotionEvent.ACTION_DOWN, MotionEvent.ACTION_UP }) {
            MotionEvent event = MotionEvent.obtain(down,SystemClock.uptimeMillis(),action,xy[0],xy[1],0);
            event.setSource(InputDevice.SOURCE_TOUCHSCREEN);
            try { sendPointerSync(event); } finally { event.recycle(); }
            if (action == MotionEvent.ACTION_DOWN) SystemClock.sleep(65);
        }
        SystemClock.sleep(850);
        expectMenu(true);
    }

    private void clickTag(String tag) {
        boolean[] clicked = {false};
        runOnMainSync(() -> {
            View view = activity.getWindow().getDecorView().findViewWithTag(tag);
            if (view != null && view.isShown() && view.isEnabled() && view.isClickable())
                clicked[0] = view.performClick();
        });
        if (!clicked[0]) throw new IllegalStateException("Unavailable menu action: " + tag);
    }

    private void openPage(String category) {
        expectMenu(false);
        clickTag("scene-menu");
        clickTag("menu-" + category);
        expectMenu(true);
    }

    private void choose(String action, String shot) throws Exception {
        clickTag(action);
        afterChoice(action,shot);
    }

    private void afterChoice(String action, String shot) throws Exception {
        expectMenu(false);
        // A UI click only queues work on the Vulkan thread. Wait for four
        // completed ticks after it, allowing both in-flight frames to retire.
        java.lang.reflect.Field handler=activity.getClass().getDeclaredField("render");
        java.lang.reflect.Field timestamp=activity.getClass().getDeclaredField("lastFrame");
        handler.setAccessible(true);
        timestamp.setAccessible(true);
        android.os.Handler render=(android.os.Handler)handler.get(activity);
        java.util.concurrent.CountDownLatch ready=new java.util.concurrent.CountDownLatch(4);
        render.post(new Runnable(){
            long previous=-1;
            @Override public void run(){
                try {
                    long current=timestamp.getLong(activity);
                    if(previous>0 && current>previous)ready.countDown();
                    previous=current;
                    if(ready.getCount()>0)render.postDelayed(this,100);
                } catch(IllegalAccessException e){ throw new AssertionError(e); }
            }
        });
        if(!ready.await(characters || fashion || luna ? 180 : (nebulae || skies || city || evening || living || atlas ? 120 : 90),java.util.concurrent.TimeUnit.SECONDS))
            throw new IllegalStateException("No frames after "+action);
        save("menu-" + shot,1500);
    }

    // performClick alone can activate a button outside the viewport. Scroll
    // the menu list and require a fully visible target before clicking.
    private void revealDestination(String tag) {
        boolean[] visible = {false};
        long deadline = SystemClock.uptimeMillis() + 10000;
        do {
            runOnMainSync(() -> {
                View scroll = activity.getWindow().getDecorView().findViewWithTag("menu-scroll");
                View target = scroll == null ? null : scroll.findViewWithTag(tag);
                if (target == null || !target.isLaidOut() || target.getHeight() == 0) return;
                int[] box = new int[2], button = new int[2];
                scroll.getLocationInWindow(box);
                target.getLocationInWindow(button);
                scroll.scrollBy(0, button[1]-box[1] + (target.getHeight()-scroll.getHeight())/2);
                Rect bounds = new Rect();
                visible[0] = target.getGlobalVisibleRect(bounds)
                    && bounds.width() == target.getWidth() && bounds.height() == target.getHeight();
            });
            if (visible[0]) return;
            SystemClock.sleep(100);
        } while (SystemClock.uptimeMillis() < deadline);
        throw new IllegalStateException("Cannot scroll to " + tag);
    }

    private void openCities() {
        expectMenu(false);
        clickTag("scene-menu");
        revealDestination("menu-cities");
        clickTag("menu-cities");
        expectMenu(true);
    }

    private void selectPlace(boolean flight) throws Exception {
        if (flight) {
            selectCatalog("menu-city-flights",null,"flight-1","flights","drone");
        } else {
            // Accent-free uppercase search must still return São Paulo, line 5.
            selectCatalog("menu-city-models","SAO PAULO","city-5","city-search","city-aerial");
        }
    }

    private void selectCatalog(String menuTag,String query,String tag,String searchShot,String viewShot)
            throws Exception {
        revealDestination(menuTag);
        clickTag(menuTag);
        if (query != null) {
            runOnMainSync(() -> {
                EditText field = activity.getWindow().getDecorView().findViewWithTag("city-search");
                if (field != null) field.setText(query);
            });
        }
        long deadline = SystemClock.uptimeMillis() + 120000;
        boolean[] ready = {false};
        do {
            runOnMainSync(() -> {
                ListView rows = activity.getWindow().getDecorView().findViewWithTag("city-results");
                if (rows == null || !rows.isEnabled() || rows.getChildCount()==0) return;
                View first = rows.getChildAt(0);
                ready[0] = tag.equals(first.getTag()) && first.isShown() && first.getHeight()>0
                    && rows.getFirstVisiblePosition()==0 && (query==null || rows.getCount()==1);
            });
            if (ready[0]) break;
            SystemClock.sleep(200);
        } while (SystemClock.uptimeMillis() < deadline);
        if (!ready[0]) throw new IllegalStateException("Missing catalog result: " + tag);
        if (searchShot!=null) save("menu-" + searchShot,1500);
        boolean[] selected = {false};
        runOnMainSync(() -> {
            ListView rows = activity.getWindow().getDecorView().findViewWithTag("city-results");
            View first = rows.getChildAt(0);
            if (first != null && tag.equals(first.getTag()))
                selected[0] = rows.performItemClick(first,0,rows.getItemIdAtPosition(0));
        });
        if (!selected[0]) throw new IllegalStateException("Could not select " + tag);
        afterChoice(tag,viewShot);
    }

    private void livingSequence() throws Exception {
        // Verify that a filtered runway keeps its original one-based asset ID.
        int line=0;
        try (BufferedReader input = new BufferedReader(new InputStreamReader(
                activity.getAssets().open("airfields.tsv"),"UTF-8"))) {
            String row;
            while ((row=input.readLine())!=null) {
                ++line;
                if (row.contains("\tLEMD\t") && row.contains("\t18R/36L\t")) break;
            }
            if (row==null) throw new IllegalStateException("Madrid runway 18R/36L not in airfields.tsv");
        }
        SystemClock.sleep(30000);
        openCities();
        selectCatalog("menu-city-airfields","LEMD 18R/36L","airfield-" + line,"airport-search","airport");
        openCities();
        selectCatalog("menu-city-models","SAO PAULO","city-5",null,"sao-paulo");
        for (String target : new String[]{"plaza","bridge","house","street","rain","tornado"}) {
            openCities();
            revealDestination("city-" + target);
            choose("city-" + target,target);
        }
    }

    private String citySequence() throws Exception {
        SystemClock.sleep(30000);
        openCities();
        save("menu-cities",3000);
        selectPlace(false);
        openCities();
        revealDestination("city-street");
        choose("city-street","city-street");
        String[] files = activity.getAssets().list("");
        if (files == null || !java.util.Arrays.asList(files).contains("flights.tsv"))
            return "City sequence saved. No flights.tsv, drone test skipped.";
        openCities();
        selectPlace(true);
        return "City sequence saved. Drone site captured.";
    }

    private void eveningSequence() throws Exception {
        SystemClock.sleep(30000);
        for (int profile=6; profile<=10; ++profile) {
            openPage("skies");
            String tag = "sky-" + profile;
            revealDestination(tag);
            if (profile==6) save("menu-evening",3000);
            choose(tag,tag);
        }
        openPage("camera");
        revealDestination("day-night");
        revealDestination("normal-time");
        revealDestination("earth-moon");
        save("menu-time-controls",2500);
        clickTag("menu-back");
        revealDestination("menu-solar");
        clickTag("menu-solar");
        revealDestination("earth-moon");
        choose("earth-moon","earth-moon");
    }

    private void skiesSequence() throws Exception {
        SystemClock.sleep(30000);
        String[] destinations = quickSkies
            ? new String[]{"sky-1","sky-3","sky-5"}
            : new String[]{"sky-1","sky-2","sky-3","sky-4","sky-5","sky-mars"};
        for (String tag : destinations) {
            expectMenu(false);
            clickTag("scene-menu");
            revealDestination("menu-skies");
            clickTag("menu-skies");
            expectMenu(true);
            revealDestination(tag);
            if ("sky-1".equals(tag)) save("menu-skies",3000);
            choose(tag,tag);
        }
    }

    private void nebulaSequence() throws Exception {
        SystemClock.sleep(30000);
        if (handOnly) {
            openPage("atlas");
            revealDestination("nebula-15");
            save("menu-hand",3000);
            choose("nebula-15","nebula-15");
            return;
        }
        if (extendedNebulae) {
            for (String tag : new String[] {"nebula-15","nebula-6","nebula-7","nebula-8","nebula-13","cosmos-4","cosmos-5"}) {
                openPage("atlas");
                if ("nebula-6".equals(tag)) {
                    revealDestination("nebula-14");
                    revealDestination("nebula-8");
                    save("menu-nebulae-extended",3000);
                } else if ("cosmos-4".equals(tag)) {
                    revealDestination("cosmos-6");
                    revealDestination("cosmos-1");
                    save("menu-cosmic-tour",3000);
                }
                revealDestination(tag);
                choose(tag,tag);
            }
            return;
        }
        for (int slot=1; slot<=5; ++slot) {
            openPage("atlas");
            if (slot==1) save("menu-nebulae",5000);
            String tag = "nebula-" + slot;
            choose(tag,tag);
        }
    }

    private void landSequence() throws Exception {
        SystemClock.sleep(30000);
        openPage("land");
        save("menu-land",5000);
        choose("land-1","land-1");
        for (int slot : new int[] {2,3,6,10}) {
            openPage("land");
            choose("land-" + slot,"land-" + slot);
        }
        openPage("atlas");
        save("menu-scales",5000);
        choose("cosmos-4","cosmos-4");
        openPage("atlas");
        choose("cosmos-5","cosmos-5");
    }

    private void openAtlasAction(String tag) {
        expectMenu(false);
        clickTag("scene-menu");
        expectMenu(true);
        revealDestination(tag);
    }

    private void expectSelections(String... tags) {
        for (String tag : tags) {
            boolean[] selected = {false};
            runOnMainSync(() -> {
                View item = activity.getWindow().getDecorView().findViewWithTag(tag);
                selected[0] = item!=null && item.isSelected();
            });
            if (!selected[0]) throw new IllegalStateException("Missing selection " + tag);
        }
    }

    private void expectEllenControls() {
        expectSelections("char-sex-2");
        boolean[] valid = {false};
        runOnMainSync(() -> {
            View decor = activity.getWindow().getDecorView();
            valid[0] = decor.findViewWithTag("char-ellen-credit") != null
                && decor.findViewWithTag("char-hair-0") == null
                && decor.findViewWithTag("char-wardrobe") != null;
        });
        if (!valid[0]) throw new IllegalStateException("Unexpected V2 controls or missing attribution");
    }

    private void fashionSequence() throws Exception {
        SystemClock.sleep(30000);
        for (String tag : new String[]{"menu-characters","char-sex-2","char-motion-0"}) {
            openAtlasAction(tag);
            clickTag(tag);
        }
        for (int index=0; index<6; ++index) {
            openAtlasAction("char-wardrobe");
            expectEllenControls();
            expectSelections("char-motion-0","char-display-0");
            if (index>0) expectSelections("char-frame-1");
            clickTag("char-wardrobe");
            expectSelections("char-fashion-" + Math.max(0,index-1));
            String tag = "char-fashion-" + index;
            revealDestination(tag);
            if (index==0) save("menu-fashion-list",1500);
            choose(tag,"fashion-" + index);
        }
        openAtlasAction("char-wardrobe");
        expectSelections("char-frame-1");
        clickTag("char-wardrobe");
        expectSelections("char-fashion-5");
        clickTag("menu-back");
        revealDestination("char-atlas");
        choose("char-atlas","fashion-return");
        openAtlasAction("atlas-free");
        clickTag("menu-close");
        expectMenu(false);
    }

    private void characterSequence() throws Exception {
        SystemClock.sleep(35000);
        tapMenu();
        revealDestination("menu-characters");
        save("menu-char-entry",2500);
        choose("menu-characters","char-portrait");

        // The permanent corner button must now reopen the studio controls.
        openAtlasAction("char-sex-0");
        expectSelections("char-sex-0","char-motion-1","char-frame-0");
        save("menu-char-controls",2500);
        revealDestination("char-hair-2");
        clickTag("char-hair-2");
        openAtlasAction("char-wardrobe");
        clickTag("char-wardrobe");
        revealDestination("char-outfit-21");
        save("menu-char-wardrobe",2500);
        choose("char-outfit-21","char-outfit");

        openAtlasAction("char-frame-1");
        clickTag("char-frame-1");
        openAtlasAction("char-motion-2");
        choose("char-motion-2","char-walk");
        openAtlasAction("char-sex-1");
        choose("char-sex-1","char-man");
        openAtlasAction("char-environment-1");
        clickTag("char-environment-1");
        openAtlasAction("char-display-2");
        choose("char-display-2","char-weights");

        openAtlasAction("char-wardrobe");
        expectSelections("char-hair-2","char-frame-1","char-motion-2","char-sex-1",
                         "char-environment-1","char-display-2");
        clickTag("char-wardrobe");
        expectSelections("char-outfit-21");
        clickTag("menu-back");

        // Use the same viewing conditions in both V2 captures.
        revealDestination("char-display-0");
        clickTag("char-display-0");
        for (String tag : new String[]{"char-motion-0","char-environment-0","char-sex-2"}) {
            openAtlasAction(tag);
            clickTag(tag);
        }
        openAtlasAction("char-wardrobe");
        expectEllenControls();
        expectSelections("char-motion-0","char-environment-0","char-display-0");
        clickTag("char-wardrobe");
        expectSelections("char-fashion-0");
        clickTag("menu-back");
        revealDestination("char-frame-0");
        choose("char-frame-0","char-ellen");
        openAtlasAction("char-frame-1");
        expectSelections("char-sex-2","char-frame-0");
        choose("char-frame-1","char-ellen-body");
        openAtlasAction("char-wardrobe");
        expectSelections("char-sex-2","char-frame-1","char-motion-0","char-display-0");
        // The second model has a separate wardrobe. Changing it must not
        // discard the original wardrobe or the selected hairstyle.
        clickTag("char-wardrobe");
        revealDestination("char-fashion-4");
        clickTag("char-fashion-4");
        openAtlasAction("char-sex-0");
        clickTag("char-sex-0");
        openAtlasAction("char-wardrobe");
        expectSelections("char-sex-0","char-hair-2");
        clickTag("char-wardrobe");
        expectSelections("char-outfit-21");
        clickTag("menu-back");
        revealDestination("char-sex-2");
        clickTag("char-sex-2");
        openAtlasAction("char-wardrobe");
        clickTag("char-wardrobe");
        expectSelections("char-fashion-4");
        clickTag("menu-back");
        revealDestination("char-atlas");
        choose("char-atlas","char-return");
        openAtlasAction("atlas-free");
        clickTag("menu-close");
        expectMenu(false);
    }

    private void atlasSequence() throws Exception {
        save("menu-atlas-start",30000);
        tapMenu();
        save("menu-atlas-home",2500);
        choose("atlas-free","atlas-free");
        String[] destinations = {"earth","saturn","galaxy","nebula","encounters"};
        for (int i=0; i<destinations.length; ++i) {
            String tag = "poi-" + (i+1);
            openAtlasAction(tag);
            choose(tag,"atlas-" + destinations[i]);
            if (i==0) {
                // The centre stays at 47.5% width. Each gesture starts at 15%
                // separation. Scale by 1.25 and its reciprocal to test both ways.
                runOnMainSync(() -> gesture(2,-.01875f,.1875f,0));
                afterChoice("spread","atlas-zoom-in");
                runOnMainSync(() -> gesture(2,.015f,.12f,0));
                afterChoice("pinch","atlas-zoom-out");
            }
        }
    }

    private void terrainSequence() throws Exception {
        SystemClock.sleep(30000);
        tapMenu();
        save("menu-explore",5200);
        clickTag("menu-solar");
        choose("solar-4","orbital");
        openPage("camera");
        choose("horizon","horizon");
        openAtlasAction("visit");
        choose("visit","terrain-impact");
        openAtlasAction("return-atlas");
        choose("return-atlas","terrain-return");
        openPage("worlds");
        choose("system-next","frontier");
        openPage("worlds");
        choose("planet-next","desert");
        openPage("weather");
        choose("vegetation","green");
        openPage("weather");
        choose("fauna","records");
    }

    private void menuSequence() throws Exception {
        save("menu-initial",30000);
        tapMenu();
        save("menu-home",5000);
        clickTag("menu-worlds");
        save("menu-worlds",1600);
        clickTag("menu-back");
        clickTag("menu-close");
        expectMenu(false);

        openPage("worlds");
        choose("system-next","system");
        openPage("worlds");
        choose("planet-next","planet");
        openPage("camera");
        save("menu-controls",1600);
        choose("pause","paused");
        openPage("camera");
        choose("faster","faster");

        openPage("solar");
        choose("solar-4","earth");
        openAtlasAction("visit");
        save("menu-lab",1600);
        choose("visit","visit");
        openAtlasAction("return-atlas");
        choose("return-atlas","return");

        openPage("weather");
        save("menu-weather",1600);
        choose("climate","climate");
        openPage("weather");
        choose("weather-next","event");
        openPage("atlas");
        choose("scene-2","atlas");
        openPage("atlas");
        choose("cosmos-5","cmb"); // Keep the legacy test_menu.sh filename.
    }

    private void save(String name,long delay) throws Exception {
        SystemClock.sleep(delay);
        if (!activity.hasWindowFocus()) throw new IllegalStateException("App is not in foreground");
        Bitmap b=getUiAutomation().takeScreenshot();
        if(b==null)throw new IllegalStateException("No frame available");
        try(FileOutputStream out=activity.openFileOutput(name+".png",Context.MODE_PRIVATE)) {
            if(!b.compress(Bitmap.CompressFormat.PNG,100,out)) throw new IllegalStateException(name);
        } finally {b.recycle();}
    }
    private boolean paperCheck(String script) throws Exception {
        java.util.concurrent.ArrayBlockingQueue<String> result = new java.util.concurrent.ArrayBlockingQueue<>(1);
        runOnMainSync(() -> {
            android.webkit.WebView stage = activity.getWindow().getDecorView().findViewWithTag("paper-stage");
            stage.evaluateJavascript(script, result::offer);
        });
        return "true".equals(result.poll(5, java.util.concurrent.TimeUnit.SECONDS));
    }

    private void paperSequence() throws Exception {
        long deadline = SystemClock.elapsedRealtime() + 120000;
        while (!paperCheck("!!document.getElementById('loading') && document.getElementById('loading').hidden")) {
            if (SystemClock.elapsedRealtime() > deadline) throw new AssertionError("Paper images missing");
            SystemClock.sleep(800);
        }
        save("paper-city",4500);
        if (!paperCheck("$('talk').click(); $('speech').click(); $('speaker').textContent==='Mafioso'"))
            throw new AssertionError("Dialogue did not advance");
        save("paper-line",4000);
        for (int i=1; i<=3; i++) {
            if (!paperCheck("$('pages').children["+i+"].click(); $('speech').hidden && page==="+i))
                throw new AssertionError("Sheet selection failed");
            save("paper-view"+i,4000);
        }
        if (!paperCheck("$('in').click(); zoom>1") || !paperCheck("$('reset').click(); zoom===1"))
            throw new AssertionError("Paper camera");
    }

    @Override public void onStart() {
        Bundle report = new Bundle();
        try {
            if (update) ChannelFixture.enable(getTargetContext());
            Intent intent = new Intent(Intent.ACTION_MAIN);
            intent.setClassName(getTargetContext(),paper ? "org.spacetime.PaperActivity" : "org.spacetime.MainActivity");
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity = startActivitySync(intent);
            if (luna) {
                clickTag("scene-menu");
                revealDestination("menu-luna");
                choose("menu-luna","street-player");
                runOnMainSync(() -> {
                    View root = activity.getWindow().getDecorView();
                    View menuButton = root.findViewWithTag("scene-menu");
                    View stick = root.findViewWithTag("player-stick");
                    int[] a = new int[2], b = new int[2];
                    menuButton.getLocationOnScreen(a);
                    stick.getLocationOnScreen(b);
                    if (a[1]+menuButton.getHeight() > b[1]) throw new AssertionError("Controls overlap");
                });
                clickTag("player-low");
                afterChoice("player-low","street-low");
                clickTag("player-guard");
                clickTag("player-menu");
                report.putString("stream","Atlas street controls ready.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if (paper) {
                paperSequence();
                report.putString("stream","Paper scene, dialogue and character sheets verified.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if (update) {
                // The test operator approves Android dialogs. Replacement stops this process.
                SystemClock.sleep(240000);
                throw new IllegalStateException("Package replacement timed out");
            }
            if(fashion){
                fashionSequence();
                report.putString("stream","Fashion sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(characters){
                characterSequence();
                report.putString("stream","Character sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(atlas){
                atlasSequence();
                report.putString("stream","Atlas sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(living){
                livingSequence();
                report.putString("stream","Living sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(city){
                report.putString("stream",citySequence());
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(evening){
                eveningSequence();
                report.putString("stream","Evening sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(skies){
                skiesSequence();
                report.putString("stream","Skies sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(nebulae){
                nebulaSequence();
                report.putString("stream","Nebulae sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(land){
                landSequence();
                report.putString("stream","Land sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(archive){
                SystemClock.sleep(30000);
                openPage("weather");
                save("menu-maps",5000);
                choose("cloud-days","modis");
                save("menu-modis-later",13000);
                report.putString("stream","Archive sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(terrain){
                terrainSequence();
                report.putString("stream","Terrain sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if (menu) {
                menuSequence();
                report.putString("stream","Menu sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(gas) {
                SystemClock.sleep(23000);
                // Three fingers on the left side of the opening view.
                runOnMainSync(() -> {
                    event(1,MotionEvent.ACTION_DOWN,.10f,.11f);
                    for(int i=1;i<3;i++)event(i+1,MotionEvent.ACTION_POINTER_DOWN|(i<<8),.10f,.11f);
                    for(int i=2;i>0;i--)event(i+1,MotionEvent.ACTION_POINTER_UP|(i<<8),.10f,.11f);
                    event(1,MotionEvent.ACTION_UP,.10f,.11f);
                });
                for(int i=0;i<12;i++)save("gas"+i,4100);
                report.putString("stream","Gas sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if(evolution) {
                SystemClock.sleep(26000);
                for(int i=0;i<6;i++)gesture(3,.23f,.15f,0);
                save("rain",16500);
                for(int i=0;i<2;i++)gesture(3,.23f,.15f,0);
                save("aggregate",6700);
                gesture(3,.23f,.15f,0);
                save("binary",8000);
                gesture(3,.23f,.15f,0);
                save("holes",8000);
                fourFingerSwipe(.78f);
                gesture(3,-.25f,.15f,0);
                for(int i=0;i<5;i++)runOnMainSync(()->gesture(3,0,.15f,0));
                save("rings",20500);
                report.putString("stream","Evolution sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if (impact) {
                impactSequence();
                report.putString("stream","Impact sequence saved. Night vision toggled on and off.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            if (formation) {
                SystemClock.sleep(19000);
                fourFingerSwipe(.27f);
                save("cloud",6500);
                for(int i=1;i<=7;i++) save("formation"+i,14000);
                fourFingerSwipe(.77f);
                save("return",6500);
                report.putString("stream","Formation sequence saved.");
                finish(Activity.RESULT_OK,report);
                return;
            }
            save("initial",22000);
            gesture(2,0,.15f,850);
            save("no-grid",3800);
            gesture(3,-.27f,.15f,0);
            save("solar",4500);
            gesture(3,0,.15f,0);
            save("earth",14000);
            gesture(2,-.065f,.28f,0);
            save("pinch",5500);
            report.putString("stream","Five captures saved for visual inspection.");
            finish(Activity.RESULT_OK,report);
        } catch(Throwable t) {
            report.putString("stream",t.toString());
            finish(Activity.RESULT_CANCELED,report);
        }
    }
}
