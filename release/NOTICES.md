# Source and licenses

This independent release bundles modules from [SDR++ Brown Modules v1.1](https://github.com/thejasonhowell/sdrpp-brown-modules/tree/v1.1). See COPYING for the GNU GPL v3. Original attributions and license notices remain in the accompanying source package.

* [SDR++ Standard](https://github.com/AlexandreRouma/SDRPlusPlus/tree/bad387c032d7299b6927a0c462cf98eaedaba835) provides the Standard plugin interfaces. IT++ and mbelib apply only to Brown.
* [SDR++ Brown](https://github.com/sannysanoff/SDRPlusPlusBrown/tree/c4535db9403c85e0088496f609ed04aa1fba6feb) provides the plugin interfaces and upstream VHF decoder by cropinghigh and other contributors. DSD Legacy modifies its sample reader and UI status handling. The application itself is not included.
* [IT++](https://github.com/mmeidlinger/itpp/tree/d29deaf7560ed84818a82aa2cc6e4b9337ee9017) is statically linked in DSD Legacy. See IT++-COPYING.
* [mbelib](https://github.com/szechyjs/mbelib/tree/9a04ed5c78176a9965f3d43f7aa1b1f5330e771f) is compiled into DSD Legacy. See mbelib-COPYRIGHT.

The matching source ZIP contains the module sources, relevant Brown and Standard source directories, pinned dependency archives and build scripts. Upstream licenses and notices apply to their respective components.
