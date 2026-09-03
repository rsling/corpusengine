<page-bgjobs class="background-jobs">
    <preloader-spinner if={isLoading}></preloader-spinner>
    <div if={isInfoVisible} class="bgInfo z-depth-3">
        <i class="material-icons notranslate small left">info_outline</i>
        {_("BGjobsExplanation")}
        <button type="button" onclick={toggleInfo} class="bgInfoClose btn btn-flat btn-floating"
                aria-label={_("close")} title={_("close")}>
            <i class="material-icons notranslate small left" aria-hidden="true">close</i></button>
    </div>
    <div if={!isInfoVisible} class="right">
        <button type="button" onclick={toggleInfo} class="bgInfoOpen btn btn-flat btn-floating mr-2"
                aria-label={_("info")} title={_("info")}>
            <i class="material-icons notranslate small left" aria-hidden="true">info_outline</i></button>
    </div>
    <div if={isSuperUser}>
       <ui-switch
                label-id={_("bj.showAllJobs")}
                inline=1
                name="allJobs"
                riot-value={allJobs}
                on-change={onShowAllJobsChange}
                class="lever-right mr-4">
        </ui-switch>
        <ui-switch
                label-id={_("bj.autorefresh")}
                inline=1
                name="autorefresh"
                riot-value={autorefresh}
                on-change={onAutorefreshChange}
                class="lever-right mr-8">
        </ui-switch>
        <ui-input
                placeholder={_("search")}
                inline={true}
                riot-value={searchQuery}
                size=12
                ref="filter"
                floating-dropdown={true}
                on-input={onQueryChange}
                suffix-icon={searchQuery !== "" ? "close" : "search"}
                suffix-icon-label={searchQuery !== "" ? _("cancel") : _("search")}
                on-suffix-icon-click={onSuffixIconClick}>
        </ui-input>
    </div>
    <table if={jobs.length} class="table">
        <thead>
            <th if={allJobs}>{capitalize(_("user"))}</th>
            <th>{_("description")}</th>
            <th>{_("bj.started")}</th>
            <th class="nowrap">{_("bj.estimation")}</th>
            <th>{_("bj.duration")}</th>
            <th>{_("bj.status")}</th>
            <th>{_("bj.progress")}</th>
            <th></th>
        </thead>
        <tbody each={job, idx in showJobs}>
            <tr class={inactive: job.actions == "N/A" && job.status[1] != "Completed"}>
                <td if={allJobs}>
                    {job.user}
                </td>
                <td>
                    <a target="_blank" href={job.url}
                            if={job.status[1] == "Completed"}>{job.desc}</a>
                    <span if={job.status[1] != "Completed"}>{job.desc}</span>
                    ({job.corpus})
                </td>
                <td>{job.starttime.substr(0, 10)}
                    &nbsp;{job.starttime.substr(10, 9)}
                </td>
                <td>{job.status[1] == "Running" ? job.esttime : ""}</td>
                <td>
                    <virtual if={job.starttime && job.endtime}>
                        {new Date((new Date(job.endtime) - new Date(job.starttime))).toISOString().slice(11, -5)}
                    </virtual>
                </td>
                <td class="statusColumn">
                    <span class="status status_{job.status[0]}">
                        {job.status[1].replace(/Uninterruptible sleep|Interruptible sleep/, 'Running')}
                    </span>
                    <i if={isSuperUser}
                            class="material-icons material-clickable jobDetail"
                            onclick={onStatusDetailClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("info")}>info_outline</i>
                </td>
                <td>{job.progress}%</td>
                <td>
                    <div class="flex">
                        <a href={job.status[1] == "Completed" ? job.url : null}
                                class="btn btn-flat btn-floating bjTooltip {disabled: job.status[1] != 'Completed'}"
                                data-tooltip={_("showResults")}>
                            <i class="material-icons" aria-hidden="true">visibility</i>
                        </a>
                        <button type="button" onclick={onNotificationClick.bind(this, job.jobid)}
                                if={["Running","Uninterruptible sleep","Interruptible sleep"].includes(job.status[1])}
                                class="btn btn-flat btn-floating bjTooltip"
                                data-tooltip={job.notify ? _("stopNotification") : _("getNotification")}
                                aria-label={job.notify ? _("stopNotification") : _("getNotification")}>
                            <i class="material-icons notranslate">{job.notify ? "notifications_off" : "notifications"}</i>
                        </button>
                        <div if={isSuperUser && job.actions != "N/A"}>
                            <button type="button" class="dropdown-trigger btn btn-flat btn-floating"
                                    data-target="jobMenu{idx}">
                                <i class="material-icons notranslate" aria-hidden="true">more_horiz</i>
                            </button>
                            <ul if={job.actions != "N/A"}
                                    id="jobMenu{idx}"
                                    class="dropdown-content">
                                <li each={action in job.actions}>
                                    <button type="button" class="button_reset"
                                            onclick={onActionClick.bind(this, job, action)}>
                                        {action}
                                    </button>
                                </li>
                            </ul>
                        </div>
                    </div>
                </td>
            </tr>
            <tr if={job.options && job.feature}>
                <td if={allJobs}></td>
                <td colspan="7" class="featureOptions">
                    <span class="feature">{getFeatureLabel(job.feature)}</span>
                    <span each={option in job.options}>
                        {_(option[0])}: <b>{String(option[1]).length > 50 ? (option[1].substring(0, 47) + "...") : option[1]}</b>
                    </span>
                    <span if={!job.options.length}>
                        {_("defaultOptions")}
                    </span>
                </td>
            </tr>
        </tbody>
    </table>
    <ui-pagination if={jobs.length > 10}
            actual={page}
            count={jobs.length}
            items-per-page={itemsPerPage}
            show-prev-next=1
            on-change={onPageChange}
            on-items-per-page-change={onItemsPerPageChange}></ui-pagination>
    <div if={!jobs.length && !isLoading} class="empty">
        <i class="material-icons notranslate">work_outline</i>
        <h4>{searchQuery ? _("nothingFound") : _("bj.noBgJobs")}</h4>
    </div>

    <script>
        require("./bgjobs.scss")
        const {AppStore} = require('core/AppStore.js')
        const {Connection} = require('core/Connection.js')
        const {Auth} = require('core/Auth.js')
        const {UserDataStore} = require('core/UserDataStore.js')
        const {Url} = require("core/url.js")


        this.tooltipClass = ".bjTooltip"
        this.mixin("tooltip-mixin")
        this.allJobs = false
        this.page = 1
        this.itemsPerPage = UserDataStore.getOtherData("pageBgjobsItemsPerPage") || 20
        this.isInfoVisible = UserDataStore.getOtherData("bgjobsInfoInvisible") ? !UserDataStore.getOtherData("bgjobsInfoInvisible") : true
        this.searchQuery = ""
        this.searchTimeout = null
        this.autorefresh = AppStore.data.bgJobsAutorefresh
        this.jobs = []
        this.isLoading = true
        this.isSuperUser = Auth.isSuperUser()
        

        initialize(){
            const urlQuery = Url.getQuery()

            if (urlQuery.hasOwnProperty('alljobs'))
                this.allJobs = urlQuery.alljobs === "1" || urlQuery.alljobs === "true" || urlQuery.alljobs === true
            
            if (urlQuery.hasOwnProperty('page')) 
                this.page = (urlQuery.page * 1)
            
            if (urlQuery.hasOwnProperty('size'))
                this.itemsPerPage = urlQuery.size * 1

            if (urlQuery.hasOwnProperty('q')) 
                this.searchQuery = urlQuery.q
            
            if (urlQuery.hasOwnProperty('autorefresh')) {
                // Update store when URL explicitly sets false
                if (urlQuery.autorefresh === "0" || urlQuery.autorefresh === "false") {
                    AppStore.data.bgJobsAutorefresh = false
                }
                this.autorefresh = urlQuery.autorefresh === "1" || urlQuery.autorefresh === "true" || urlQuery.autorefresh === true
            }
            this.update()
        }
        this.initialize()


        refreshJobs() { 
            let jobsSnapshot = AppStore.data.bgJobs ? AppStore.data.bgJobs.slice() : [] 
            this.filterJobs(this.searchQuery, jobsSnapshot)
            this.isLoading = false
            this.update()
        }

        onStatusDetailClick(evt){
            evt.preventUpdate = true
            let content = "<b>cmd:</b><br>" + htmlEscape(evt.item.job.cmd).replaceAll("\n", "<br>") + "<br>"
                    + "<b>jobid:</b><br>" + htmlEscape(evt.item.job.jobid).replaceAll("\n", "<br>") + "<br>"
                    + (evt.item.job.stderr ? ("<b>stderr:</b><br>" + htmlEscape(evt.item.job.stderr).replaceAll("\n", "<br>")) : "")
                    + (evt.item.job.stdout ? ("<br><br><b>stdout:</b><br>" + htmlEscape(evt.item.job.stdout).replaceAll("\n", "<br>")) : "")
            Dispatcher.trigger("openDialog", {
                tag: "raw-html",
                opts: {
                    content: content
                }
            })
        }

        onShowAllJobsChange(allJobs){
            this.allJobs = allJobs
            Url.updateQuery({alljobs: allJobs})
            AppStore.loadBgJobs(allJobs)
        }

        onAutorefreshChange(autorefresh){
            this.autorefresh = autorefresh
            Url.updateQuery({autorefresh: autorefresh})
            AppStore.data.bgJobsAutorefresh = autorefresh
            if (autorefresh) {
                AppStore.loadBgJobs(this.allJobs)
            } else {
                clearTimeout(AppStore.data.bgJobsTimer)
                AppStore.data.bgJobsTimer = null
            }
        }

        onQueryChange(query){
            this.searchQuery = query
            clearTimeout(this.searchTimeout)
            this.searchTimeout = setTimeout(() => {
                this.filterJobs(query)
            }, 200)
            Url.updateQuery({q: this.searchQuery})
        }

        filterJobs(query, bgJobs){
            query = query && query.trim().toLowerCase()
            let columns = ["user", "desc", "corpus", "status", "starttime"]
            let filteredJobs = []
            let jobsToSort = []

            if (!bgJobs) {
                bgJobs = AppStore.data.bgJobs || []
            }

            if (!bgJobs || !bgJobs.length) {
                this.jobs = []
                this.calculatePagination()
                return
            }

            if(query && query.length >= 2){
                for (let item of bgJobs) {
                    // Check each column, exit early on first match
                    let matches = columns.some(col => 
                        col == "status" ? item[col][1].toLowerCase().includes(query) : item[col].toLowerCase().includes(query))
                    
                    if (matches) 
                        jobsToSort.push(item);
                }
            } else{
                jobsToSort = bgJobs.slice()
            }
            
            // Sort: running jobs first (by starttime desc), then others (by starttime desc)
            jobsToSort.sort((a, b) => {
                // Treat "Running", "Interruptible sleep", "Uninterruptible sleep" as running
                let aRunning = ["running", "interruptible sleep", "uninterruptible sleep"].includes(a.status[1].toLowerCase())
                let bRunning = ["running", "interruptible sleep", "uninterruptible sleep"].includes(b.status[1].toLowerCase())
                
                // If one is running and the other isn't, running comes first
                if (aRunning && !bRunning) return -1
                if (!aRunning && bRunning) return 1
                
                // Both have same running status, sort by starttime (newest first)
                let dateA = new Date(a.starttime)
                let dateB = new Date(b.starttime)
                
                // Handle invalid dates
                if (isNaN(dateA.getTime()) && isNaN(dateB.getTime())) return 0
                if (isNaN(dateA.getTime())) return 1  // Push invalid dates to the end
                if (isNaN(dateB.getTime())) return -1
                
                return dateB - dateA
            })
 
            this.jobs = jobsToSort

            if(this.page > Math.ceil(this.jobs.length / this.itemsPerPage)){
                this.page = 1
            }
            this.calculatePagination()
        }

        onActionClick(job, action){
            Connection.get({
                url: window.config.URL_BONITO + "jobproxy",
                data: {
                    task: "signal_job",
                    signame: action,
                    jobid: job.jobid
                }
            })
                    .xhr.always(response => {
                        AppStore.loadBgJobs(this.allJobs)
                    })
        }

        calculatePagination(){
            this.showJobs = this.jobs.slice((this.page - 1) * this.itemsPerPage, this.page * this.itemsPerPage)
        }

        onPageChange(page){
            this.page = page
            this.calculatePagination()
            this.update()
            Url.updateQuery({page: page})
        }

        onItemsPerPageChange(itemsPerPage){
            this.itemsPerPage = itemsPerPage
            this.calculatePagination()
            this.update()
            Url.updateQuery({size: itemsPerPage})
            UserDataStore.saveOtherData({
                pageBgjobsItemsPerPage: itemsPerPage
            })
        }

        onNotificationClick(jobid){
            let job = this.jobs.find(job => job.jobid === jobid)
            Connection.get({
                url: window.config.URL_BONITO + "jobproxy",
                data: {task: "job_change", jobid: jobid, key: job.notify ? "notifyrm" : "notify"},
                done: (payload) => {
                    SkE.showToast(_(job.notify ? "isNotNotified" : "isNotified"))
                    job.notify = !job.notify
                    this.update()
                },
                fail: this.onFail.bind(this, _("mailToggleFail"))
            })
        }

        onFail(defaultError, payload){
            SkE.showError(payload.error ? payload.error : defaultError)
        }

        onSuffixIconClick(){
            if(this.searchQuery !== ""){
                this.searchQuery = ""
                this.filterJobs("")
                Url.updateQuery({q: ""})
                this.update()
            }
            this.refs.filter.focus()
        }

        prevPage(){
            if(this.page > 1){
                this.onPageChange(this.page - 1)
            }
        }

        nextPage(){
            if(this.page < Math.ceil(this.jobs.length / this.itemsPerPage)){
                this.onPageChange(this.page + 1)
            }
        }

        reloadStart(){
            this.isLoading = true
            this.update()
        }

        toggleInfo(){
            this.isInfoVisible = !this.isInfoVisible
            UserDataStore.saveOtherData({
                bgjobsInfoInvisible: !this.isInfoVisible
            })
            this.update()
        }

        this.on("before-mount", () => {
            AppStore.data.bgJobsNotify = false // shown => hide red dot notification
            Dispatcher.trigger('BGJOBS_UPDATED') // redraw header
        })

        this.on('mount', () => {
            AppStore.loadBgJobs(this.allJobs)            
            AppStore.data.bgJobsNotify = false // shown => no red notification
            AppStore.data.bgJobsPrev = []
            if (!this.allJobs && AppStore.data.bgJobs && AppStore.data.bgJobs.length) {
                this.refreshJobs()
            }
            Dispatcher.on('BGJOBS_LOADING', this.reloadStart)
            Dispatcher.on('BGJOBS_UPDATED', this.refreshJobs)
            Dispatcher.on("RESULT_PREV_PAGE", this.prevPage.bind(this))
            Dispatcher.on("RESULT_NEXT_PAGE", this.nextPage.bind(this))
        })

        this.on('updated', () => {
            $(".dropdown-trigger", this.root).dropdown({constrainWidth: false})
        })

        this.on('before-unmount', () => {
            Dispatcher.off('BGJOBS_LOADING', this.reloadStart)
            Dispatcher.off('BGJOBS_UPDATED', this.refreshJobs)
            Dispatcher.off("RESULT_PREV_PAGE", this.prevPage.bind(this))
            Dispatcher.off("RESULT_NEXT_PAGE", this.nextPage.bind(this))
        })
    </script>
</page-bgjobs>
