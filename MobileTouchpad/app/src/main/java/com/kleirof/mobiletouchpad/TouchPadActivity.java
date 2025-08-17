package com.kleirof.mobiletouchpad;

import android.os.Build;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.Toast;

import androidx.appcompat.app.AppCompatActivity;
import androidx.drawerlayout.widget.DrawerLayout;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;

public class TouchPadActivity extends AppCompatActivity {
    private DatagramSocket socket;
    private InetAddress serverAddress;
    private String serverIp;
    private BlockingQueue<byte[]> sendQueue = new LinkedBlockingQueue<>();
    private volatile boolean running = true;

    private float accDx = 0, accDy = 0;
    private long lastSendTime = 0;
    private final long SEND_INTERVAL_MS = 3;
    private final float MOVE_THRESHOLD = 0.5f;

    private DrawerLayout drawerLayout;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_touch_pad);

        drawerLayout = findViewById(R.id.drawer_layout);

        // 全屏沉浸式
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            getWindow().setDecorFitsSystemWindows(false);
            final WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            );
        }
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        serverIp = getIntent().getStringExtra("SERVER_IP");
        if (serverIp == null || serverIp.isEmpty()) {
            Toast.makeText(this, "未获取到服务器IP", Toast.LENGTH_SHORT).show();
            finish();
            return;
        }

        try {
            socket = new DatagramSocket();
            socket.setBroadcast(true);
            serverAddress = InetAddress.getByName(serverIp);
        } catch (Exception e) {
            e.printStackTrace();
            Toast.makeText(this, "网络初始化失败", Toast.LENGTH_SHORT).show();
            finish();
        }

        new Thread(this::sendLoop).start();

        View touchArea = findViewById(R.id.touch_area);
        touchArea.setOnTouchListener(new View.OnTouchListener() {
            private float lastX, lastY;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        lastX = event.getX();
                        lastY = event.getY();
                        accDx = accDy = 0;
                        break;
                    case MotionEvent.ACTION_MOVE:
                        float dx = event.getX() - lastX;
                        float dy = event.getY() - lastY;
                        accDx += dx;
                        accDy += dy;
                        lastX = event.getX();
                        lastY = event.getY();

                        long now = System.currentTimeMillis();
                        if (now - lastSendTime >= SEND_INTERVAL_MS) {
                            if (Math.abs(accDx) >= MOVE_THRESHOLD || Math.abs(accDy) >= MOVE_THRESHOLD) {
                                queueTouchEvent((byte) 1, accDx, accDy);
                                accDx = accDy = 0;
                                lastSendTime = now;
                            }
                        }
                        break;
                    case MotionEvent.ACTION_UP:
                        break;
                }
                return true;
            }
        });

        Button disconnectBtn = findViewById(R.id.disconnect_btn);
        disconnectBtn.setOnClickListener(v -> {
            running = false;
            if (socket != null && !socket.isClosed()) {
                socket.close();
            }
            Toast.makeText(this, "已断开连接", Toast.LENGTH_SHORT).show();
            finish();
        });
   }

    private void queueTouchEvent(byte action, float x, float y) {
        ByteBuffer buffer = ByteBuffer.allocate(9);
        buffer.order(ByteOrder.LITTLE_ENDIAN);
        buffer.put(action);
        buffer.putFloat(x);
        buffer.putFloat(y);

        sendQueue.clear();
        sendQueue.offer(buffer.array());
    }

    private void sendLoop() {
        while (running) {
            try {
                byte[] data = sendQueue.take();
                DatagramPacket packet = new DatagramPacket(data, data.length, serverAddress, 8888);
                socket.send(packet);
            } catch (Exception e) {
                runOnUiThread(() ->
                        Toast.makeText(this, "发送失败", Toast.LENGTH_SHORT).show()
                );
            }
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        running = false;
        if (socket != null && !socket.isClosed()) {
            socket.close();
        }
    }
}
