# deepin-terminal AT-SPI 测试套件

## 来源与权威数据

- **应用**: deepin-terminal
- **来源**: feature-driven 全量生成（场景一），无 xlsx 用例文件
- **源用例数**: 98 条（9 个模块）
- **规范用例**: `normalized/*.yaml`
- **元素映射表**: `element-map.yaml`（由测试/开发维护，不随代码提交）
- **生成产物**: `yaml/` + `cases_mapped.yaml`

## 复现命令

```bash
# Stage A: 源码扫描
python3 <skill>/at-spi-coverage/scripts/coverage_stats.py --src . --cpp-only

# Stage B: 规范化校验
python3 <skill>/at-case-authoring/scripts/validate_cases.py tests/at/normalized/ --element-map tests/at/element-map.yaml

# Stage C: 生成
python3 <skill>/at-case-generator/scripts/parse_cases_standard.py --input tests/at/normalized/ --output tests/at/.work/modules/ --app deepin-terminal
python3 <skill>/at-case-generator/scripts/element_manifest.py --element-map tests/at/element-map.yaml --output tests/at/element-coverage-manifest.yaml
# 主 agent 逐模块映射 → .work/modules/*.output.json
python3 <skill>/at-case-generator/scripts/pipeline_assemble.py --modules tests/at/.work/modules/ --output tests/at/ --manifest tests/at/element-coverage-manifest.yaml --generate-mapped tests/at/cases_mapped.yaml
python3 <skill>/at-case-generator/scripts/cover.py --element-map tests/at/element-map.yaml --testdir tests/at/yaml/ --coverage-report tests/at/coverage-report.yaml --unreachable tests/at/unreachable.yaml --threshold 100

# Stage D: 验证
youqu at validate --gate 5 --cases-mapped tests/at/cases_mapped.yaml
youqu at validate --gate 4 --generate-output tests/at/yaml/
```

## 执行与依赖

- Python 3.12+, PyYAML
- youqu-ai (`pip install youqu-ai`)
- 运行时 smoke 需桌面环境或 `xvfb-run -a -s "-screen 0 1920x1080x24" dbus-run-session --`

## 覆盖率

- 元素总数: 108
- 已覆盖: 97
- 人工豁免: 11
- 覆盖率: 100%
