package com.kleirof.mobiletouchpad;

import android.content.Intent;
import android.os.Bundle;

import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;
import androidx.appcompat.app.AppCompatActivity;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.RecyclerView;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends AppCompatActivity implements
        NetworkDiscovery.DiscoveryListener,
        DeviceListAdapter.OnDeviceClickListener {

    private RecyclerView devicesRecyclerView;
    private DeviceListAdapter adapter;
    private ProgressBar progressBar;
    private TextView emptyText;
    private Button refreshButton;
    private List<NetworkDiscovery.DiscoveredService> devices = new ArrayList<>();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        // 初始化视图
        devicesRecyclerView = findViewById(R.id.devicesRecyclerView);
        progressBar = findViewById(R.id.progressBar);
        emptyText = findViewById(R.id.emptyText);
        refreshButton = findViewById(R.id.refreshButton);

        // 设置RecyclerView
        devicesRecyclerView.setLayoutManager(new LinearLayoutManager(this));
        adapter = new DeviceListAdapter(devices, this);
        devicesRecyclerView.setAdapter(adapter);

        // 刷新按钮点击事件
        refreshButton.setOnClickListener(v -> {
            startDiscovery();
        });

        // 开始首次搜索
        startDiscovery();
    }

    private void startDiscovery() {
        progressBar.setVisibility(View.VISIBLE);
        emptyText.setVisibility(View.GONE);
        devicesRecyclerView.setVisibility(View.VISIBLE);
        NetworkDiscovery.discoverServices(this);
    }

    @Override
    public void onDiscoveryStarted() {
        runOnUiThread(() -> {
            progressBar.setVisibility(View.VISIBLE);
        });
    }

    @Override
    public void onDiscoveryFinished(List<NetworkDiscovery.DiscoveredService> services) {
        runOnUiThread(() -> {
            progressBar.setVisibility(View.GONE);
            devices.clear();
            devices.addAll(services);
            adapter.updateDevices(devices);

            if (services.isEmpty()) {
                emptyText.setVisibility(View.VISIBLE);
                devicesRecyclerView.setVisibility(View.GONE);
            } else {
                emptyText.setVisibility(View.GONE);
                devicesRecyclerView.setVisibility(View.VISIBLE);
            }
        });
    }

    @Override
    public void onError(String message) {
        runOnUiThread(() -> {
            progressBar.setVisibility(View.GONE);
            Toast.makeText(this, "搜索失败: " + message, Toast.LENGTH_SHORT).show();
            if (devices.isEmpty()) {
                emptyText.setVisibility(View.VISIBLE);
                devicesRecyclerView.setVisibility(View.GONE);
            }
        });
    }

    @Override
    public void onDeviceClick(NetworkDiscovery.DiscoveredService device) {
        // 处理设备点击
        Intent intent = new Intent(this, TouchPadActivity.class);
        intent.putExtra("SERVER_IP", device.ipAddress);
        startActivity(intent);
    }
}