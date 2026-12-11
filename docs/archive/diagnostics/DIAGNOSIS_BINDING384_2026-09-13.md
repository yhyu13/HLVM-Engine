# Diagnosis — TestPathTraceGI binding-384 — 2026-09-13

**结论先行：shader 把 UAV 声明在 set 0（nvrhi legacy 模式 u0→binding 384），而 FGIPass
的 v248 代码把 UAV 放进了第二个 binding layout（set 1）——每条 RT 管线创建都报
"Set 0, Binding 384 not declared"，UAV 写入被静默丢弃（黑图）。修复 = 引擎侧合并回
单 layout / 单 binding set。代价：放弃 v22 split 想解决的 barrier 排序隔离（未观察到回归）。**

## 症状与时间线

- 2026-09-08 cron 的 Test.h 完整性修复（3cad48e，return-false 现在真的失败）让
  TestPathTraceGI 由"假绿"变红；cron 开了卡（PENDING_PICK re-opened）后停滞 4 天。
- 错误签名：`vkCreateRayTracingPipelinesKHR(): ... Set 0, Binding 384, variable
  "Output" ... not declared in the pipeline layout`（DeviceManagerVk5_Misc.cpp:117 转储）。

## 定位过程（每条都有锚点）

1. `384 = URegShift`（FGIPass.h:345 注释：TRegShift=0, SRegShift=128, BRegShift=256,
   URegShift=384）→ 384 就是 shader 的 `register(u0)` = `Output`。
2. shader 侧：共享 shader `Private/Renderer/Shader/GI/GIPathTracing.hlsl:88-96` 注释
   明说"回到 TestCornellBoxGI 单 binding-set 模式"，UAV 全在默认 space（set 0）。
   spirv-cross 反射两个 blob 证实：Output 都在 set 0 / binding 384。
3. 引擎侧：FGIPass.cpp v248 把 UAV 塞进独立 layout（`AddBindingLayout(UAVBindingLayout)`
   → set 1）。**shader 已回退、引擎没回退**——cron 双侧 churn 的半成品状态。
4. 关键反证：TestReSTIR_GI_Temporal 同样报错（它的 log 里也有 binding-384 ERROR），
   但断言阈值更宽所以"通过"——这解释了为什么红只出现在一个测试上。

## 修复（FGIPass.cpp + FGIPass.h）

- `CreateBindingLayout`：5 个 UAV 项并入主 Builder（set 0），删除独立 UAV layout。
- `DispatchRays`：UAV 项并入 SRVBuilder，单 binding set dispatch。
- **顺序陷阱**：`ValidateAgainstLayout` 逐项比对——layout 里 t9 数组必须排在 UAV 之后
  （binding set 是 builder 项在前、t9 数组循环追加在后）。第一次合并就撞了这个
  （"set slot=384, layout slot=9"），已修。
- 删除 `UAVBindingLayout` 成员及 Shutdown 清理。

## 验证

- TestPathTraceGI：红 → 绿（validation 错误消失）。
- TestReSTIR_GI_Temporal：绿 → 绿（log 里的 binding-384 ERROR 也消失）。
- TestPathTraceTriangle（第三个 FGIPass 用户）：绿。
- Runtime 全套件：45/45 绿，EXIT=0 —— 完整性修复后首次全绿。

## 教训

- **"通过"不等于"正确"**：ReSTIR 在绑定完全坏掉的情况下绿了很久。测试断言要
  覆盖输出像素，不只是"没崩"。
- **双侧 revert 要原子完成**：shader 回退单 set、引擎保持双 layout 的中间态比
  任何一侧的错误状态都糟——它静默。
