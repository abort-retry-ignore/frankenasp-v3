package asp

import (
	"encoding/json"
	"testing"
)

func TestPrepareFactoryDeployment(t *testing.T) {
	const path = "vendor/etc/audio-algorithms/asp.cfg"
	const source = `{"Pipelines":{"Other":{"Passthrough":false},"Speaker":{"Passthrough" : false}}}`
	const expected = `{"Pipelines":{"Other":{"Passthrough":false},"Speaker":{"Passthrough" : true}}}`
	for _, tc := range []struct {
		name, path, raw, before, after, mode string
	}{
		{"qualified", path, source, source, expected, "bundled"},
		{"wrong input digest", path, source, expected, expected, "bundled"},
		{"wrong output digest", path, source, source, source, "bundled"},
		{"duplicate", path, `{"Pipelines":{"Speaker":{"Passthrough":false,"Passthrough":false}}}`, "", expected, "bundled"},
		{"string", path, `{"Pipelines":{"Speaker":{"Passthrough":"false"}}}`, "", expected, "bundled"},
		{"already true", path, expected, expected, expected, "bundled"},
		{"wrong path", "system/etc/asp.cfg", source, source, expected, "bundled"},
		{"missing scoped key", path, `{"Pipelines":{"Other":{"Passthrough":false}}}`, "", expected, "bundled"},
		{"live", path, source, source, expected, "live"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			before := tc.before
			if before == "" {
				before = tc.raw
			}
			recipe, err := json.Marshal(factoryBooleanTransform{
				Schema: factoryTransformSchema, Path: tc.path,
				Selector:     []string{"Pipelines", "Speaker", "Passthrough"},
				BeforeSHA256: hashString(before), AfterSHA256: hashString(tc.after),
			})
			if err != nil {
				t.Fatal(err)
			}
			plan := AssetPlan{
				Schema:    ReleaseSchemaV4,
				Files:     map[string][]byte{factoryTransformPath: recipe},
				Installed: []ReleaseFile{{Path: factoryTransformPath, Role: "data", InstallTo: factoryTransformDestination}},
			}
			items := map[string][]byte{tc.path: []byte(tc.raw)}
			got, err := PrepareFactoryDeployment(plan, items, tc.mode)
			if tc.name == "qualified" {
				if err != nil || string(got[path]) != expected {
					t.Fatalf("deployment = %q, %v", got[path], err)
				}
			} else if err == nil {
				t.Fatal("unqualified transform accepted")
			}
			if string(items[tc.path]) != tc.raw {
				t.Fatal("changed verified factory snapshot")
			}
		})
	}
}
