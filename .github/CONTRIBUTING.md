# Contributing to RTLPlayground

Thanks for taking the time to contribute! Every thoughtful bug report, documentation improvement, and code change makes this project better.

## Testing your changes

Test your code on the relevant hardware and ensure that the existing test suite runs. You do not necessarily need to add tests for new features, however for complex work you may find it makes it easier to work with.

## Reporting issues

Search existing issues first. For a bug report, include steps to reproduce, expected and actual behaviour, and your environment. Discuss substantial changes before starting work in [Matrix](https://matrix.to/#/#rtlplayground:matrix.org) or by starting a [discussion](https://github.com/OWNER/REPO/discussions).

## Pull requests

Keep pull requests focused on one change, and follow the template. Link any related issues and respond to review feedback constructively. Be aware that reviewer time is the most limited resource for the project.

## Beyond code

Code is only one way to help. You can improve documentation, reproduce an issue, suggest clearer wording, or help someone get started.

## Tips for all contributions
- Be concise in all text, do not waste everyone's time by (for example) explaining obvious code.
- Don't add unnecessary comments that just say the same thing as the code.
- Use #define to document the meaning of hardcoded values where appropriate.
- When adding support for a device, it is assumed that things work, you do not need to state in documentation that a device works.
- If your PR is large, consider breaking it into smaller PRs if possible.
- Review timing depends on maintainer availability and goodwill; please do not tag maintainers for faster review.
- Your change should be applicable to as many people as possible and we expect it implement a widely used standard or feature.
- The total available size of the firmware is limited, you should aim to ensure that BANK space is minimally increased. BANK size is available in the build output and `tools/bank_occupancy.sh`.