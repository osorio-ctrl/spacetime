package org.spacetime;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;
import java.io.FileOutputStream;

/** On-device smoke test. All synthetic input is local to this app's window. */
public final class OrbitProbe extends Instrumentation {
    private Activity activity;
    private long start;
    private boolean update, formation;
    private float pointerY=.5f;
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        formation = args != null && "yes".equals(args.getString("formation"));
        update = args != null && "yes".equals(args.getString("update"));
        start();
    }

    private void event(int n, int action, float center, float span) {
        runOnMainSync(() -> {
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
        });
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
    private void save(String name,long delay) throws Exception {
        SystemClock.sleep(delay);
        if (!activity.hasWindowFocus()) throw new IllegalStateException("App is not in foreground");
        Bitmap b=getUiAutomation().takeScreenshot();
        if(b==null)throw new IllegalStateException("No frame available");
        try(FileOutputStream out=activity.openFileOutput(name+".png",Context.MODE_PRIVATE)) {
            if(!b.compress(Bitmap.CompressFormat.PNG,100,out)) throw new IllegalStateException(name);
        } finally {b.recycle();}
    }
    @Override public void onStart() {
        Bundle report = new Bundle();
        try {
            if (update) ChannelFixture.enable(getTargetContext());
            Intent intent = new Intent(Intent.ACTION_MAIN);
            intent.setClassName(getTargetContext(),"org.spacetime.MainActivity");
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity = startActivitySync(intent);
            if (update) {
                // The test operator approves Android dialogs. Replacement stops this process.
                SystemClock.sleep(240000);
                throw new IllegalStateException("Package replacement timed out");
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
