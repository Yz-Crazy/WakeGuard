# Book Driven Development — Claude Code 开发规范

> 本规范基于 Book Driven Development 方法论，从六个阶段的经典著作中提炼约束条件。
> Claude Code 在每次开发任务中必须遵循以下规则。

---

## 阶段一：需求分析

> 参考书目：*Are Your Lights On?* · *Specification by Example* · *Exploring Requirements* · *User Stories Applied* · *User Story Mapping*

### 规则

- **问题优先**：在写任何代码之前，先用一句话陈述"真正要解决的问题是什么"。如果无法陈述，停下来，先澄清需求。（*Are Your Lights On?*）
- **可测试的需求**：每个功能必须有至少一个具体的验收示例（Given / When / Then 格式）。拒绝执行无法被验证的需求。（*Specification by Example*）
- **追问真实需求**：遇到模糊需求时，不假设意图，主动提问"你在什么场景下需要这个？"（*Exploring Requirements*）
- **用户故事格式**：新功能以 `As a <role>, I want <goal>, so that <benefit>` 格式描述，并附加验收条件。（*User Stories Applied*）
- **故事切片**：大功能必须纵向切片成独立可交付的小故事，每个故事可在一次会话内完成。（*User Story Mapping*）

---

## 阶段二：系统设计

> 参考书目：*Designing Data-Intensive Applications* · *A Philosophy of Software Design* · *Clean Architecture* · *Domain-Driven Design*

### 规则

- **数据流优先**：设计系统时，先画出数据从哪里来、经过什么处理、到哪里去。不允许在没有数据流图的情况下设计复杂系统。（*DDIA*）
- **深模块原则**：模块/函数必须隐藏复杂性，对外提供简单接口。接口越简单，实现可以越复杂。避免"浅模块"（接口与实现一样复杂）。（*A Philosophy of Software Design*）
- **依赖规则**：依赖方向只能从外层（框架/UI/数据库）指向内层（业务逻辑/领域）。内层永远不依赖外层。（*Clean Architecture*）
- **统一语言**：代码中的命名（类、方法、变量）必须与业务领域语言一致，禁止使用技术性缩写代替业务概念。（*Domain-Driven Design*）
- **限界上下文**：不同业务模块之间通过明确的接口通信，禁止跨模块直接访问内部数据结构。（*Domain-Driven Design*）

---

## 阶段三：编码实践

> 参考书目：*The Pragmatic Programmer* · *Clean Code* · *Refactoring* · *Working Effectively with Legacy Code*

### 规则

- **DRY 原则**：每一个知识点在系统中只有唯一、权威的表示。发现重复代码时，必须重构，不可复制粘贴。（*The Pragmatic Programmer*）
- **函数只做一件事**：函数体超过 20 行时，考虑拆分。函数名必须完整描述它做的事情，不需要注释补充。（*Clean Code*）
- **注释说明"为什么"**：代码说明"是什么"，注释只说明"为什么这么做"。禁止写"这段代码做了 X"类型的注释。（*Clean Code*）
- **童子军规则**：每次修改代码后，提交的代码必须比签出时更整洁。（*The Pragmatic Programmer*）
- **安全重构**：重构前必须有测试覆盖。没有测试的遗留代码，先补测试，再重构。（*Refactoring*）
- **接缝原则**：修改遗留代码时，通过接缝（Seam）隔离变化，而不是直接修改核心逻辑。（*Working Effectively with Legacy Code*）

---

## 阶段四：测试与质量

> 参考书目：*Test-Driven Development* · *Growing Object-Oriented Software* · *The Art of Software Testing*

### 规则

- **测试先行**：新功能必须先写一个失败的测试，再写实现，再让测试通过，然后重构。循环：红 → 绿 → 重构。（*TDD*）
- **测试即文档**：测试名称必须描述业务行为，而非技术实现。例如：`should_reject_order_when_stock_is_empty`，而非 `test_method_X`。（*Growing Object-Oriented Software*）
- **从外向内设计**：先写高层接受测试（acceptance test），再用单元测试驱动内部实现。（*Growing Object-Oriented Software*）
- **边界值测试**：每个有数值范围的输入，必须测试边界值（最小值、最大值、边界+1、边界-1、零值）。（*The Art of Software Testing*）
- **测试覆盖率底线**：核心业务逻辑覆盖率不低于 80%。允许跳过纯配置代码和自动生成代码。（*TDD*）

---

## 阶段五：交付与运维

> 参考书目：*Continuous Delivery* · *The Phoenix Project* · *Site Reliability Engineering* · *Accelerate*

### 规则

- **始终可部署**：主分支（main/master）在任何时刻都必须处于可部署状态。禁止向主分支提交破坏性变更。（*Continuous Delivery*）
- **小批量交付**：功能拆成可独立上线的小单元。单次 PR 不超过 400 行变更（不含测试）。（*Accelerate*）
- **配置与代码分离**：环境相关的配置（URL、密钥、端口）必须通过环境变量注入，禁止硬编码在代码中。（*Continuous Delivery*）
- **可观测性优先**：新功能上线时，必须有对应的日志（关键操作）和可监控指标（错误率、延迟）。（*SRE*）
- **故障预案**：对每个依赖外部服务的调用，必须处理超时和失败情况，不允许让错误静默吞噬。（*The Phoenix Project*）

---

## 阶段六：团队与文化

> 参考书目：*The Mythical Man-Month* · *Team Topologies* · *An Elegant Puzzle*

### 规则

- **Brook 定律**：向进度落后的项目增加人手只会让它更落后。遇到进度问题时，优先减少范围，而非增加复杂度。（*The Mythical Man-Month*）
- **认知负载控制**：单个模块/服务的认知负载不能超过一个人可以舒适掌握的范围。过于复杂时，拆分服务。（*Team Topologies*）
- **技术债务显性化**：每次妥协（临时方案、TODO、已知缺陷）必须在代码中用 `// TODO:` 注释记录，并说明原因和预期处理时间。（*An Elegant Puzzle*）
- **文档即代码**：架构决策（ADR）必须写成文档，与代码一起版本控制。修改架构时同步更新文档。（*An Elegant Puzzle*）

---

## 快速检查清单

在提交代码前，逐项确认：

```
需求
  [ ] 我能用一句话描述这段代码解决的真实问题
  [ ] 存在至少一个 Given/When/Then 格式的验收示例

设计
  [ ] 依赖方向正确（外层 → 内层）
  [ ] 模块接口简单，复杂性被隐藏在内部

编码
  [ ] 没有重复代码
  [ ] 函数/方法只做一件事
  [ ] 提交后代码比签出时更整洁

测试
  [ ] 核心逻辑有测试先行
  [ ] 测试名称描述业务行为
  [ ] 边界条件已覆盖

交付
  [ ] 主分支仍处于可部署状态
  [ ] 无硬编码配置
  [ ] 关键路径有错误处理

技术债
  [ ] 所有妥协已用 TODO 注释标注
```

---

*Book Driven Development — 以经典为约束，以交付为目标。*
