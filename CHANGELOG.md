# Changelog

## [4.7.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.6.1...v4.7.0) (2026-12-29)


### Features

* Remove pugixml dependency ([#457](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/457)) ([6844998](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/684499811a6e840c3edf5b5cb7a4419e88f61a58))


### Chores

* Add copilot instructions ([#455](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/455)) ([1abfada](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/1abfada0d40519afa536aed1b96414d2a5ac5721))

## [4.6.1](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.6.0...v4.6.1) (2026-12-24)


### Bug Fixes

* Cross compiled filenames being stripped ([#453](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/453)) ([38827d0](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/38827d01c879b1bd206a770438959cc3420b76d9))

## [4.6.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.5.0...v4.6.0) (2026-12-16)


### Features

* Lower the required C++ standard from C++20 to C++17 ([#442](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/442)) ([28458ed](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/28458ed30396d92a4ed9e3471a02fdc9cc7de8a3))


### Bug Fixes

* Cascading errors could overwrite previous reported errors ([#444](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/444)) ([9d814c1](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/9d814c16826b2dd34873b87c914e815b7643839d))
* Std::terminate being called when throwing from a step fixture TearDown while handling a step failure ([#444](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/444)) ([9d814c1](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/9d814c16826b2dd34873b87c914e815b7643839d))

## [4.5.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.4.0...v4.5.0) (2026-12-01)


### Features

* Optimized ContextStorage implementation ([#427](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/427)) ([2eabd09](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/2eabd09012665016ae8d4b48109e36693e4ad0a0))


### Bug Fixes

* Solve msvc issue with gtest dynamic linking ([#439](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/439)) ([636a2c9](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/636a2c95c4e5f4f6d50d27444fd1aa7e07db47b4))
* Step invocation failures without error messages (undefined, ambiguous) do not result in the error flag being set for after scenario hooks ([#437](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/437)) ([7485042](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/7485042b0583f563b1fbafc4bb68be83fa4988b3))


### Chores

* Move example project to the root of the repository ([#420](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/420)) ([261e218](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/261e218bfb55609e75f24e0ee4031f1eba1a68f6))
* Update dependencies ([#424](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/424)) ([adc1aa7](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/adc1aa78482a58e93cc4d351f400a05faa4b77cc))

## [4.4.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.3.0...v4.4.0) (2026-10-26)


### Features

* Add --repeat option ([#406](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/406)) ([00dfc8c](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/00dfc8cbaf7ef3740838c71fd2a9d6c02819624c))
* Add cucumber_discover_tests function to integrate with ctest ([#413](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/413)) ([f6eb4c7](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/f6eb4c7981c331bf3b4faa4a7ee79591b281f6e7))
* Add PARAMETER_MAP key-value mapping for custom parameters ([#417](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/417)) ([5d99b69](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/5d99b693fb5528e9f2fa4dbd3d8bf35b014b0fcb))


### Bug Fixes

* Add missing DefinitionRegistration.hpp include in Paramter.hpp ([#407](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/407)) ([2504131](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/25041315e0e4026f33842ecdfabbf842868f9d8b)), closes [#318](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/318)


### Chores

* Remove unnecessary nesting in dependencies.cpm.cmake ([#403](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/403)) ([c42fe45](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/c42fe454eb5415f5b1d51ae27d5e13eabe3754e1))

## [4.3.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.2.0...v4.3.0) (2026-10-03)


### Features

* Move separate modules to cucumber.io ([#394](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/394)) ([e7e0622](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/e7e0622736c995bd87ae593f713f999f3fae1560))

## [4.2.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.1.0...v4.2.0) (2026-09-01)


### Features

* Add plugin support ([#378](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/378)) ([71acefc](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/71acefce7b03a9d96eebe445b5e2080354f90c5c))
* Expose scenario information in scenario and step hooks ([#369](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/369)) ([fae5994](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/fae5994294754a0a024c20d219370b66928cdb68))
* Use cucumber/tag-expressions ([#385](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/385)) ([c4c1bd5](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/c4c1bd567c57fc3b52b96c6837da1f1adc41e69e))


### Bug Fixes

* Add early parse-error reporting during feature collection ([#369](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/369)) ([fae5994](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/fae5994294754a0a024c20d219370b66928cdb68))
* Catch exceptions while constructing a step fixture ([#364](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/364)) ([ca918d5](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/ca918d5d7bf8e00af49e4ea6af3395a024302761))


### Chores

* Update cucumber messages and gherkin versions ([#376](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/376)) ([0d8152f](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/0d8152f2dfaaa55596c570c072f1ca1efe2de224))

## [4.1.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.0.1...v4.1.0) (2026-07-03)


### Features

* Add optional RE2 regex engine support ([#336](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/336)) ([874dfb5](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/874dfb5ca5b566ad4b6eff2f786bfac765700e52))

## [4.0.1](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v4.0.0...v4.0.1) (2026-03-19)


### Bug Fixes

* Update custom parameter type in the README.md ([#306](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/306)) ([8133173](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/8133173aade5a838cc7aeab03398e9ba5b08b994))


### Chores

* Add [[nodiscard]] attribute to relevant methods for better optimization and added std::move where needed ([#299](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/299)) ([bfefd04](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/bfefd0442ba1069fc43f15253bf2da6a104f951b))
* Add ExecutionContext to Steps.hpp ([#304](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/304)) ([637b3c2](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/637b3c20008210974db838c441473f6fc33902a8))
* Update dependencies ([#305](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/305)) ([325fb4c](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/325fb4ca3f55aff346f976f4b91ea8100ea0fb65))

## [4.0.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v3.1.1...v4.0.0) (2026-03-05)


### ⚠ BREAKING CHANGES

* rewrite to use cucumber messages ([#273](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/273))

### Features

* Rewrite to use cucumber messages ([#273](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/273)) ([751ffd9](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/751ffd90bb9dc94828e3beab95f7cf98dc26c668))

## [3.1.1](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v3.1.0...v3.1.1) (2025-11-21)


### Bug Fixes

* Resolve runtime static initialization order dependencies ([#254](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/254)) ([#258](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/258)) ([a45c85d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a45c85d95cfe07d8c87b0ed5107c15982e86fe0d))
* Revert IsEscapeCharacter signed char change ([#253](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/253)) ([52d8a5d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/52d8a5d51d76535848499a98e4b75fbe4396e665))


### Chores

* Remove unused arguments in example app ([#255](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/255)) ([410b33c](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/410b33c71d98a2fb5f6efe0c2dcf65c76f5d7eb7))

## [3.1.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v3.0.0...v3.1.0) (2025-11-17)


### Features

* Add option to print steps that have not been used ([#227](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/227)) ([8554d3b](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/8554d3ba78470bdb6f4c230fb00c287d1c276348))
* Replace custom CucumberAssertHelper with custom EmptyTestEventListener implementation ([#220](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/220)) ([1331877](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/1331877f14802808468846945fdb50a7a15a75b8))
* Replace string-replace based tag parsing with official cucumber tag parsing ([#226](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/226)) ([f5e0631](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/f5e0631c3e6ae97f952564e64da3a5149f0acaea))


### Chores

* Add IWYU directives to engine/Step.hpp and engine/StringTo.hpp ([#238](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/238)) ([f5e3ffd](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/f5e3ffdcedcd8cb93e3808a4b79d20d32d8142b6))
* Use correct hash for codeql-action v4.31.2 ([#245](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/245)) ([42a2338](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/42a2338d85fcccdb6890b576426878a831f3019e))

## [3.0.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v2.1.0...v3.0.0) (2025-09-16)


### ⚠ BREAKING CHANGES

* follow the Gherkin standard by not differentiating between step types ([#199](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/199))

### Features

* Add gherkin doc string support ([#214](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/214)) ([9a4615f](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/9a4615fbd7cfb7ab56ccb970bd1c6f6fac60553c))
* Follow the Gherkin standard by not differentiating between step types ([#199](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/199)) ([e85ecc0](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/e85ecc0a3502229f7a438d372c3c8db60c2d764b))
* Use IWYU pragma: private to indicate to IWYU the proper use of the library ([#201](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/201)) ([beb8065](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/beb8065d90ba4e5ec5342f6012aed7dec08b61f9))

## [2.1.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v2.0.0...v2.1.0) (2025-06-30)


### Features

* Expose parameter registration interface ([#190](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/190)) ([b3655ec](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/b3655ece25faba31ef4f0d81f173d1c266abd050))
* Improve nested step console output ([#194](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/194)) ([d64e692](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/d64e692c1351825b6e657d51b6cd89db2f0e82b0))


### Chores

* Add missing cmake dependencies ([#197](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/197)) ([c66792b](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/c66792b0d854facb3783cf971ec0bc4696e2b910))
* Correct settings.json ([#193](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/193)) ([4a0749f](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/4a0749f89e12c707c67a31c88f80cbe64e54c4f6))

## [2.0.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v1.1.0...v2.0.0) (2025-06-12)


### ⚠ BREAKING CHANGES

* full support for cucumber expressions ([#180](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/180))

### Features

* Full support for cucumber expressions ([#180](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/180)) ([f031eec](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/f031eec76e632a2701e7ed98827085e4ce75e6fe))


### Bug Fixes

* Correct spelling of ScopedFeatureContext in ContextManager and related files ([a76cdd4](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a76cdd47a8fb0f65ef76b203cf1f791310939593))
* **hooks:** Changed context to ScenarioContext for BEFORE/AFTER_STEP hook ([#175](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/175)) ([a76cdd4](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a76cdd47a8fb0f65ef76b203cf1f791310939593))
* **hooks:** Don't execute the current scope when an error occurs during a before hook ([#174](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/174)) ([1c7fcde](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/1c7fcde3dd140ce3f9c7327e66e2a73344625328))

## [1.1.0](https://github.com/philips-software/amp-cucumber-cpp-runner/compare/v1.0.0...v1.1.0) (2025-04-03)


### Features

* Add error handling without invoking the google test test environment ([#104](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/104)) ([08d653f](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/08d653fe47d31d7e070195f7536d4f32e03180e6))
* Add option to disable fetch externals ([#161](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/161)) ([#166](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/166)) ([5513d57](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/5513d5759e9a019adea9930b76e85fadd1bff45c))
* Add workflows similar to amp-embedded-infra-lib, restructure components ([#84](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/84)) ([2386d9e](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/2386d9e571d92f8180167d95611be62f4d4509e5))
* Added single include header that exposes all required interfaces in the cucumber_cpp namespace ([#149](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/149)) ([bb8e89a](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/bb8e89aa5988a3fa23539560b1bfe382358e9934))
* Pinned windows sdk to version 10.0.26100 ([842cfd4](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/842cfd418512471cf2fa83d80e0b719a5d423284))
* Refactor and add tests for Step and StepRegistry ([#89](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/89)) ([3d824cb](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/3d824cb1a0c4824339d2e89b39801bc62c37a60e))
* Update devcontainer to 5.6.2 ([#150](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/150)) ([842cfd4](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/842cfd418512471cf2fa83d80e0b719a5d423284))


### Chores

* Removed unnecessary member function pointer ([#88](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/88)) ([562ea5d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/562ea5db3bd4643c3304d4758fdc301ccb804bca))
* Update nlohmann::json to latest main ([#165](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/165)) ([a8ba3f7](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a8ba3f77ed411ee79c92f306cdcfd3e19d409d76))

## 1.0.0 (2024-09-27)


### ⚠ BREAKING CHANGES

* added input validation, report file and folder outpt options and added the 'run' sub-command ([#57](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/57))

### Features

* Add custom report handler ([#32](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/32)) ([051764f](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/051764f7b8459e61329272dbbad54e73b0f00293))
* Added custom fixture option for steps ([#4](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/4)) ([54099e3](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/54099e3673b430b7fa90ced531a7a201570f544d))
* Added input validation, report file and folder outpt options and added the 'run' sub-command ([#57](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/57)) ([c464620](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/c46462034574001fab1aee4479f55da1ae384f0a))
* Added InternalError with SourceLocation ([#35](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/35)) ([830ff6d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/830ff6d04635ee5d99fc1846a0cadf4aceeb572d))
* Added release please workflow ([#9](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/9)) ([103b282](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/103b2825e34579e79215b917c4387e41b59d3de5))
* Added SetUp and TearDown functions to step implementations ([#37](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/37)) ([b18e53d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/b18e53d13d80484d0ad4919cac7afd9c75fdfb3d))
* Added support for parsing step function arguments that are cv-ref qualified ([#18](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/18)) ([a1b4a9a](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a1b4a9a23e10002cf51b6bd366faeffe91ce2aa5))
* Added support for passing in a directory with feature files ([03af907](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/03af907dc65b7eca4840930a9c920570ad34d240))
* Added support for passing in a directory with feature files ([#31](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/31)) ([fd8eae6](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/fd8eae6179d844d73a758ec6a080dfc4a7138449))
* Added the ability to call other steps from any step ([#5](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/5)) ([e9eb924](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/e9eb924abec73a6ea09b07c476376da96c89ca5a))
* An undefined test result will not set the global status to undefined if it was previously a success status ([#55](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/55)) ([68b97f8](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/68b97f8c308954598c3c2f5feff183c1f2fc38b7))
* Ci.yml now builds on push to main instead of scheduled nightly ([#2](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/2)) ([f6ce586](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/f6ce58645cbd6ab2533ec9d04b43bb749fd48068))
* Context::Contains is now a const function ([#6](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/6)) ([9c2eb07](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/9c2eb073525906660a6913f7fbc367414624385e))
* Context::Get/GetShared now throws KeyNotFound instead of std::out_of_range ([#7](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/7)) ([10b83eb](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/10b83eb4d9a625f05131baefb9d565e621727ea9))
* **deps:** Bump philips-software/amp-devcontainer from v4.6.0 to v4.7.0 in /.devcontainer ([#50](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/50)) ([71987b2](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/71987b290cda5e8c009771a15baf8ec28d7db778))
* Initial commit ([5d0973b](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/5d0973bb449a0a1d3cb6b0d7ff677a4ef620fdeb))
* Pinned cucumber-messages to v26.0.1 ([#83](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/83)) ([c7ed912](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/c7ed9120ecb84b8d22212802db13b7ad498cec63))
* Provide value like access to context and table for steps and hooks ([#3](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/3)) ([60f598c](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/60f598c9acf6c131e090c5fead021f72f8a2fa22))
* Test runner engine rework to support dry running and step statistics ([#69](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/69)) ([a0e944e](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/a0e944e4ab6515e05b6b26a887f430e096e3ef0d))
* Update to official gherkin/messages cpp ([#22](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/22)) ([8d0a64a](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/8d0a64a8c88d025441c74185332bc8faa57442c0))
* Use cliutils-cli11 argument parser instead of a homebrew implementation ([#56](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/56)) ([2a44af4](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/2a44af48b829f884fd97db4d2a16610663362597))


### Bug Fixes

* Fixed --Xapp argument splitting for clang-cl/winsdk ([#8](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/8)) ([71c8273](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/71c8273fb61b503380e12f014d5da920e2ce19d2))
* Tag expression parsing for scenarios with no tags ([#65](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/65)) ([604b85d](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/604b85d195c21ee0ac40971550ee7b3ba505b43f))
* Various fixes ([#1](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/1)) ([2838230](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/28382308fcb78f20983960dac2533e533c2c9ecc))


### Chores

* Added comment to release-please access token explaining scope requirement and expiration date ([#16](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/16)) ([0481386](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/0481386279e0b13164e04d0ed33161205b06f075))
* Added PAT token for release please to access workflows ([#12](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/12)) ([bde6651](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/bde6651c024a122241ff3b1068b7bda09be1ed1d))
* **container:** Added --priveleged to runArgs for the container ([#19](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/19)) ([dee6fb9](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/dee6fb990331383a1d45d192f33169fb1182be51))
* Remove V2 naming ([#58](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/58)) ([4e60815](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/4e608154c61f35e675f320e41909e830a69e9b9d))
* Update dependabot.yml ([#14](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/14)) ([0e45ac2](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/0e45ac24e339c52c1381af78f569afcfa83d0efa))
* Updated dependabot.yml ([#53](https://github.com/philips-software/amp-cucumber-cpp-runner/issues/53)) ([1d06469](https://github.com/philips-software/amp-cucumber-cpp-runner/commit/1d06469f2af04c2c3945e933965bab1a64c37cc3))
