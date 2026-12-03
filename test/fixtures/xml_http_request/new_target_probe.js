(function xhrNewTargetProbe() {
    const requestPrototype = XMLHttpRequest.prototype;
    const getReadyState = Object.getOwnPropertyDescriptor(requestPrototype, "readyState").get;
    const getUpload = Object.getOwnPropertyDescriptor(requestPrototype, "upload").get;

    function brand(request) {
        const upload = getUpload.call(request);
        return {
            readyState: getReadyState.call(request),
            uploadTag: Object.prototype.toString.call(upload),
            uploadSameObject: getUpload.call(request) === upload
        };
    }

    function inspect(request) {
        return {
            prototypeIsXHR: Object.getPrototypeOf(request) === requestPrototype,
            prototypeIsObject: Object.getPrototypeOf(request) === Object.prototype,
            instanceOfXHR: request instanceof XMLHttpRequest,
            brand: brand(request)
        };
    }

    function changingPrototype(throwOnRead) {
        const first = Object.create(requestPrototype);
        const second = Object.create(requestPrototype);
        const sentinel = new RangeError("prototype read sentinel");
        let prototypeReads = 0;
        const target = new Proxy(function NewTarget() {}, {
            get(original, key, receiver) {
                if (key === "prototype") {
                    prototypeReads += 1;
                    if (prototypeReads === throwOnRead) throw sentinel;
                    return prototypeReads === 1 ? first : second;
                }
                return Reflect.get(original, key, receiver);
            }
        });
        try {
            const request = Reflect.construct(XMLHttpRequest, [], target);
            return Object.assign({
                prototypeReads,
                constructed: true,
                prototypeIsFirst: Object.getPrototypeOf(request) === first,
                prototypeIsSecond: Object.getPrototypeOf(request) === second
            }, inspect(request));
        } catch (error) {
            return {
                prototypeReads,
                constructed: false,
                sameSentinel: error === sentinel,
                errorName: error.name,
                errorMessage: error.message
            };
        }
    }

    function selectedPrototype(prototype) {
        let prototypeReads = 0;
        const target = new Proxy(function NewTarget() {}, {
            get(original, key, receiver) {
                if (key === "prototype") {
                    prototypeReads += 1;
                    return prototype;
                }
                return Reflect.get(original, key, receiver);
            }
        });
        const request = Reflect.construct(XMLHttpRequest, [], target);
        return Object.assign({
            prototypeReads,
            constructed: true,
            prototypeIsSelected: Object.getPrototypeOf(request) === prototype
        }, inspect(request));
    }

    class DerivedRequest extends XMLHttpRequest {}
    const ordinary = new XMLHttpRequest();
    const derived = new DerivedRequest();
    return {
        ordinary: inspect(ordinary),
        subclass: Object.assign({
            prototypeIsDerived: Object.getPrototypeOf(derived) === DerivedRequest.prototype,
            instanceOfDerived: derived instanceof DerivedRequest
        }, inspect(derived)),
        changing_prototype: changingPrototype(0),
        throws_on_second: changingPrototype(2),
        throws_on_first: changingPrototype(1),
        null_prototype: selectedPrototype(null),
        undefined_prototype: selectedPrototype(undefined),
        number_prototype: selectedPrototype(7),
        custom_null_prototype: selectedPrototype(Object.create(null))
    };
})
