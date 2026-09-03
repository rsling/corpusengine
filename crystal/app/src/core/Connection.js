const {Url} = require("core/url.js")

function createGETURL(url, query){
    url = url || "";
    let queryStr = "";

    if(query){
        if(typeof query == "string"){
            queryStr = query;
        } else if (typeof query == "object") {
            queryStr = getUrlQuery(query);
        }
    }
    if(queryStr){
        return url + (url.indexOf('?') >= 0 ? "&" : "?") + queryStr
    }
    return url
}

function getUrlQuery(queryObj){
    let query = "";
    let val;

    // query can be defined as array or dictionary
    if(Array.isArray(queryObj)){
        queryObj.forEach((q) => {
            query = addToQuery(query, q.key, q.value)
        })
    } else{
        for(let key in queryObj){
            val = queryObj[key];
            if(val !== ""){
                query = addToQuery(query, key, val)
            }
        }
    }
    return query;
}

function addToQuery(query, key, value){
    query += query == "" ? "" : "&"
    query += key + "=" + encodeURIComponent((typeof value == "boolean") ? (value + 0) : value);
    return query;
}

function checkSessionAndRedirect(request, payload, callback){
    if(!window.config.URL_RASPI){
        Dispatcher.trigger("ROUTER_GO_TO", "unauthorized")
    } else {
        Dispatcher.trigger("CHECK_SESSION_AND_REDIRECT", function(request, payload, authorized){
            if(authorized && request.fail){
                request.fail(payload.responseJSON ? payload.responseJSON : payload, request);
            }
            callback && callback(authorized, request, payload)
        }.bind(this, request, payload))
    }
}

class ConnectionClass{
    constructor(){
        this.MAX_URL_LENGTH = 2048
        this.ALWAYS_POST_KEYS = ["results_url"]
        this.lastBonitoVersion = null
        this.activeRequests = []
        this.bonitoNote = Url.getQuery().note || null
        Dispatcher.on("NOTE_CHANGED", note =>{
            this.bonitoNote = note
        })
    }

    get(request){
        if(request.loadingId){
            Dispatcher.trigger("LOADING_CHANGED", true, request.loadingId)
        }

        let converters = {
            converters: {
                "text json": function(result) {
                    try {
                        return JSON.parse(result)
                    } catch (e) {
                       try {
                            // do not fail on NaN or Infinity produced by Python json.dumps
                            return JSON.parse(result.replace(/\b(?:NaN|Infinity)\b/g, 0))
                       } catch (e){
                            return {
                                state: "parsererror",
                                error: a ? e : "No conversion from " + u + " to " + o
                            }
                       }
                    }
                }
            }
        }
        let xhrParams = this._getXhrParams(request)
        let xhr = $.ajax(Object.assign(xhrParams, converters))
            .done(this._onDone.bind(this, request))
            .fail(this._onFail.bind(this, request))
            .always(this._onAlways.bind(this, request));

        request.xhr = xhr

        this.activeRequests.push(request)

        return request
    }

    createUrl(url, query){
        return createGETURL(url, query)
    }

    abortRequest(request){
        request && request.xhr && request.xhr.abort()
    }

    download(request, format) {
        request.data.format = format
        let xhrParams = this._getXhrParams(request)
        if (xhrParams.method == 'POST') {
            var form = document.createElement("form");
            form.action = xhrParams.url
            form.method = "POST"
            form.target = "_blank"
            if (typeof xhrParams.data == "string" && xhrParams.data.indexOf('json=') == 0) {
                var input = document.createElement("textarea")
                input.name = 'json'
                input.value = decodeURIComponent(xhrParams.data.substring(5))
                form.appendChild(input)
            }
            else {
                for (var key in xhrParams.data) {
                    var input = document.createElement("textarea")
                    input.name = key
                    input.value = typeof xhrParams.data[key] === "object" ?
                            JSON.stringify(xhrParams.data[key]) :
                            xhrParams.data[key]
                    form.appendChild(input)
                }
            }
            var input = document.createElement('textarea')
            input.name = 'format'
            input.value = format
            form.appendChild(input)
            form.style.display = 'none'
            document.body.appendChild(form)
            form.submit()
            // remove form from DOM?
        }
        else {
            window.open(xhrParams.url + '&format=' + format, "_blank" + (new Date).getTime())
        }
    }

    _getXhrParams(request){
        let xhrParams = request.xhrParams || {}
        let data = request.data || {}
        let postKeys = request.postKeys || []
        let getKeys = request.getKeys || []
        let postData = {}
        let jsonData = {}
        let url = request.url || ""

        const addParamToRequest = (key, value) => {
            if(typeof value == "object"){
                jsonData[key] = value
                return
            }
            if(this.ALWAYS_POST_KEYS.includes(key) || postKeys.includes(key)){
                postData[key] = value
                return
            }
            let encoded = encodeURIComponent((typeof value == "boolean") ? (value + 0) : value)
            let param = (url.indexOf("?") >= 0 ? "&" : "?") + key + "=" + encoded
            if(url.length + param.length <= this.MAX_URL_LENGTH || key.endsWith("corpname")){
                url += param
            } else {
                postData[key] = value
            }
        }

        if(this.bonitoNote && request.url.startsWith(window.config.URL_BONITO)){
            getKeys.push("note")
            data.note = this.bonitoNote
        }
        if(!request.xhrParams || $.isEmptyObject(request.xhrParams)){
            for(let key in data){
                if(isDef(data[key])){
                    addParamToRequest(key, data[key])
                }
            }
            if(!$.isEmptyObject(jsonData)){
                addParamToRequest("json", JSON.stringify(jsonData))
            }
            if(!$.isEmptyObject(postData)){
                xhrParams.data = postData
            }
            xhrParams.method = $.isEmptyObject(postData) ? "GET" : "POST"
            if(request.contentType){
                xhrParams.contentType = request.contentType
            }
        }

        xhrParams.url = xhrParams.url || url
        xhrParams.xhrFields = {withCredentials: true}
        xhrParams.crossDomain = true
        return xhrParams
    }

    _onDone(request, payload){
        this._checkNewBonitoVersion(request, payload)
        request.done && request.done(payload, request)
    }

    _onFail(request, payload){
        if(!request.skipDefaultCallbacks){
            if(request.xhr.statusText == "abort"){
                return
            }
            if(payload.status == 401){
                checkSessionAndRedirect(request, payload)
                return
            }
            if(payload.status == 403){
                checkSessionAndRedirect(request, payload, (authorized) => {
                    authorized && Dispatcher.trigger("ROUTER_GO_TO", "corpus")
                })
                return
            }
            if (payload.status == 504) {
                SkE.showError(_("err.responseTimeOut", ["<a id=\"openFeedbackLink\" class=\"link\">" + _("sendUsFeedback") + "</a>"]))
                delay(() => {$("#openFeedbackLink").click(() => {
                    Dispatcher.trigger("closeDialog")
                    Dispatcher.trigger('openDialog', {
                        tag: 'feedback-dialog',
                        title: _('fb.feedback'),
                        buttons: [{
                            label: _("send"),
                            class: "sendFeedbackBtn btn-primary",
                            onClick: (dialog) => {
                                dialog.contentTag.refs.feedback.send()
                            }
                        }]
                    })
                })}, 500) //  wait until dialog is open
            }
        }
        if(payload.status == 429){
            Dispatcher.trigger("FUPLimitReached")
            return
        }
        if(request.fail){
            request.fail(payload.responseJSON ? payload.responseJSON : payload, request);
        }
    }

    _onAlways(request, payload){
        this.activeRequests = this.activeRequests.filter(r => r != request)
        if(!this.activeRequests.length){
            Dispatcher.trigger("NO_ACTIVE_REQUEST")
        }
        if(request.loadingId){
            Dispatcher.trigger("LOADING_CHANGED", false, request.loadingId);
        }
        if(request.xhr.statusText == "abort"){
            return
        }
        if(request.always){
            request.always(payload, request);
        }
    }

    _checkNewBonitoVersion(request, payload){
        if(request.url && request.url.indexOf(window.config.URL_BONITO) != -1){
            let version = payload && payload.api_version || null
            if(version != this.lastBonitoVersion){
                if(this.lastBonitoVersion !== null){
                    window.appUpdater && window.appUpdater.checkNow()
                }
                this.lastBonitoVersion = version
            }
        }
    }
}

class SSEConnectionClass{

    get(request){
        if(request.loadingId){
            Dispatcher.trigger("LOADING_CHANGED", true, request.loadingId)
        }

        let url = createGETURL(request.url, request.data)

        const eventSource = new EventSource(url, { withCredentials: true } )
        eventSource.onmessage = this._onMessage.bind(this, request)
        eventSource.onerror = this._onFail.bind(this, request)

        request.eventSource = eventSource

        return request
    }

    abortRequest(request){
        request && request.eventSource && request.eventSource.close()
    }

    _onMessage(request, payload){
        request.message && request.message(JSON.parse(payload.data), request)
    }

    _onFail(request, payload){
        if(!request.skipDefaultCallbacks){
            if(payload.status == 401){
                checkSessionAndRedirect(request, payload)
                return
            }
            if(payload.status == 403){
                checkSessionAndRedirect(request, payload, (authorized) => {
                    authorized && Dispatcher.trigger("ROUTER_GO_TO", "corpus")
                })
                return
            }
            if (payload.status >= 500 && payload.status < 600) {
                SkE.showError(_(payload.status == 504 ? "err.responseTimeOut" : "err.unknowServerError", ["<a id=\"openFeedbackLink\" class=\"link\">" + _("sendUsFeedback") + "</a>"]))
                delay(() => {$("#openFeedbackLink").click(() => {
                    Dispatcher.trigger("closeDialog")
                    Dispatcher.trigger('openDialog', {
                        tag: 'feedback-dialog',
                        title: _('fb.feedback'),
                        buttons: [{
                            label: _("send"),
                            class: "sendFeedbackBtn btn-primary",
                            onClick: (dialog) => {
                                dialog.contentTag.refs.feedback.send()
                            }
                        }]
                    })
                })}, 500) //  wait until dialog is open
            }
        }
        if(payload.status == 429){
            Dispatcher.trigger("FUPLimitReached")
            return
        }
        if(request.fail){
            request.fail(payload.responseJSON ? payload.responseJSON : payload, request);
        }
        this.abortRequest(request)
    }
}

export let Connection = new ConnectionClass(), SSEConnection = new SSEConnectionClass();
