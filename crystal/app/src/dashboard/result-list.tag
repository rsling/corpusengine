<result-list class="result-list">
      <div>
        <div class="right hide-on-small-only">
          <ui-switch label-id="searchHistory"
              riot-value="{historyValue}"
              class="right"
              name="historyValue"
              on-change={toggleSwitch}>
          </ui-switch>
          <ui-switch label-id="db.favouritesResults"
              riot-value="{favouritesChecked}"
              class="right"
              name="favouritesChecked"
              on-change={toggleSwitch}>
          </ui-switch>
        </div>
        <ui-filtering-list if={list.length}
            name="resultList"
            ref="resultList"
            size=20
            disable-tooltips=true
            on-show-more={listOnShowMore}
            options={options}>
        </ui-filtering-list>
        <div class="right hide-on-small-only">
            <button type="button" 
                    if={list.length}
                    class="link clear"
                    onclick={onClearListClick}>{_("deleteAll")}
            </button>
        </div>
    </div>
    <span if={!list.length}>
        <span>{_("nothingHere")}</span>
    </span>

    <script>
        require("./result-list.scss")
        const {UserDataStore} = require("core/UserDataStore.js")
        this.LABEL_SIZE = UserDataStore.PAGES_LABEL_SIZE
        this.mixin("tooltip-mixin")

        getTime(page){
            return window.Formatter.dateTime(new Date(page.timestamp * 1))
        }

        getFeatureOptions(page){
            let ret = ""
            let store = window.stores && window.stores[page.feature]
            for(let key in page.userOptions){
                let opt = page.userOptions[key]
                let label = opt.label || ""
                if(!label && opt.labelId){
                    // Remove prefix (e.g. "kw.") from labelId if exists, to get better translation key, otherwise fallback to full labelId
                    let labelId = (opt.labelId.indexOf(".") == "-1") ? opt.labelId : opt.labelId.split(".")[1]
                    label = _(labelId, {_: ""}) || _(opt.labelId)
                }

                ret += "<span>" + label.toLocaleLowerCase()
                if (isDef(opt.value) && opt.value !== "") {
                        let displayValue = opt.value
                        if(store && store.corpus && typeof store.getValueLabel === "function"){
                            try{
                                displayValue = store.getValueLabel(opt.value, key)
                            } catch(e){
                                displayValue = opt.value
                            }
                        }
                        ret += " &quot;" +
                            ((page.righttoleft && (key.startsWith("lemma") || key.startsWith("iquery"))) ? "<b class='mixed-direction'>" : "<b>") +
                            htmlEscape(riotEscape(displayValue)) +
                            "</b>&quot;"
                }
                ret += "</span>"
            }
            return ret
        }

        itemGeneratorAnnot(option) {
            return `<a href="${this.getResultUrl(option.page)}">${option.value}</a>`
        }

        itemGenerator(option){
            return `<div class='result-row'>
                      <button type="button" tabindex="-1" class='favourite btn btn-flat btn-floating tooltipped' data-tooltip="` +
                      (option.page.favourite ? _("removeFromFavourite") + '"> <i class=\'material-icons favourited\'>star</i>' : _("addToFavourite") + '"> <i class=\'material-icons\'>star_border</i>')
                      + `</button>
                      <a tabindex="-1" href="${this.getResultUrl(option.page)}" class='result-data'>
                          <span class='line'>
                              <span class='corpus'>${option.page.corpus}</span>
                              <span class='chip ${!option.page.label?'hidden':''}'><i class='material-icons notranslate tiny'>label</i> ${option.page.label}</span>
                          </span>
                          <span class='featureIco'><i class='ske-icons ${getFeatureIcon(option.page.feature)} small'></i></span>
                          <span class='feature hide-on-small-only'>${getFeatureLabel(option.page.feature)}</span>
                          <span class='opts'>${this.getFeatureOptions(option.page)}</span>
                      </a>
                      <div class='date hide-on-med-and-down'>
                        ${this.getTime(option.page)}
                      </div>
                      <button type="button" tabindex="-1" class='btn btn-flat btn-floating hide-on-small-only dropdown-trigger tooltipped' data-target=${option.value} data-tooltip="` +
                      _("labelActions") +`" data-position="top">
                          <i class="material-icons notranslate menuIcon">label${!option.page.label?'_outline': ''}</i>
                      </button>
                      <button type="button" tabindex="-1" class='delete btn btn-flat btn-floating hide-on-small-only tooltipped' data-tooltip="` +
                              (option.page.favourite ? _("removeFromFavourite") : _("removeFromHistory"))
                              + `">
                          <i class='material-icons notranslate'>delete</i>
                      </button>
                      <ul id='${option.value}' class='dropdown-content' data-value='${option.value}'>
                          <li class="serviceNode"><button type="button" class="button_reset labelAdd ${option.page.label?'disabled': ''}" ${option.page.label ? 'disabled' : ''}><i class="material-icons notranslate">add_circle</i>`
                          +_("addLabel")+`</button></li>
                          <li class="serviceNode"><button type="button" class="button_reset labelEdit ${!option.page.favourite||!option.page.label?'disabled': ''}" ${!option.page.favourite || !option.page.label ? 'disabled' : ''}><i class="material-icons">edit</i>`
                          +_("editLabel")+`</button></li>
                          <li class="serviceNode"><button type="button" class="button_reset labelDelete ${!option.page.favourite||!option.page.label?'disabled': ''}" ${!option.page.favourite || !option.page.label ? 'disabled' : ''}><i class="material-icons notranslate">delete</i>`
                          +_("removeLabel")+`</button></li>
                      </ul>
                    </div>`
        }

        initData(){
            this.favourites = []
            this.history = []
            this.list = []
            this.options = []

            this.favouritesChecked = false;
            this.historyValue = false;
        }

        refreshAttributes(){
            this.list = []
            this.options = []
            this.favourites = UserDataStore.get(`pages_favourites`).map(page => ({ ...page, favourite: 'true' }))
            this.history = UserDataStore.get(`pages_history`)

            if(!this.favouritesChecked && !this.historyValue){
              this.list = this.history.filter((page) => !UserDataStore.isPageInFavourite(page))
                          .concat(this.favourites)
                          .sort((a, b) => a.timestamp - b.timestamp)
            }
            else if(this.favouritesChecked){
              this.list = this.favourites;
            }
            else if(this.historyValue){
              this.list = this.history;
            }

            this.list.forEach((page, idx) => {
                this.options.unshift({ // oldest to bottom
                    value: idx,
                    page: page,
                    label: this.getTime(page) + " " + page.corpus + " " + page.feature + this.getFeatureOptions(page) + " " + page.label,
                    generator: this.itemGenerator,
                    class: "resultItem"
                })
            })
        }

        toggleSwitch(value, name){
          this[name] = value

          // Only one switch can be on
          if (value){
              (name == "favouritesChecked") ? this.historyValue = false : this.favouritesChecked = false
          }

          this.update()
        }

        this.initData()
        this.refreshAttributes()

        onClearListClick(evt){
          Dispatcher.trigger("openDialog", {
              small: true,
              showCloseButton: true,
              content: this.favouritesChecked ? _("removeAllFavouriteConfirmation") : _("removeAllHistoryConfirmation"),
              buttons: [{
                  label: _("remove"),
                  class: "btn-primary",
                  onClick: function(dialog, modal){
                      !this.favouritesChecked && UserDataStore.clearData('pages_history')
                      !this.historyValue && UserDataStore.clearData('pages_favourites')
                      modal.close()
                  }.bind(this)
              }]
          })
        }

        getResultUrl(page){
            return window.stores[page.feature].getUrlToResultPage(Object.assign({
                corpname: page.corpname
            }, page.data))
        }

        getPageByNode(node){
            let idx = $(node).closest("li[data-value]").data("value")
            return this.list[idx]
        }

        bindDeleteClick(){
            $(this.root).off("click.resultListDelete", ".delete")
                .on("click.resultListDelete", ".delete", function(evt){
                evt.preventDefault()
                evt.stopPropagation()
                let page = this.getPageByNode(evt.target)
                if(!page){
                    return
                }
                if (page.favourite){
                  Dispatcher.trigger("openDialog", {
                      small: true,
                      showCloseButton: true,
                      content: _("removeFromFavouriteConfirmation"),
                      buttons: [{
                          label: _("remove"),
                          class: "btn-primary",
                          onClick: function(dialog, modal){
                              UserDataStore.togglePageFavourites(false, page)
                              modal.close()
                          }.bind(this)
                      }]
                  })
                }
                else{
                  Dispatcher.trigger("openDialog", {
                      small: true,
                      showCloseButton: true,
                      content: _("removeFromHistoryConfirmation"),
                      buttons: [{
                          label: _("remove"),
                          class: "btn-primary",
                          onClick: function(dialog, modal){
                              UserDataStore.removePageFromHistory(page)
                              modal.close()
                          }.bind(this)
                      }]
                  })
                }
            }.bind(this))
        }

        bindFavouriteToggle(){
            $(this.root).off("click.resultListFavourite", ".favourite")
                .on("click.resultListFavourite", ".favourite", function(evt){
                evt.preventDefault()
                evt.stopPropagation()
                let page = this.getPageByNode(evt.target)
                if(page){
                    if(page.favourite){
                        UserDataStore.togglePageFavourites(false, page)
                    } else {
                        if(UserDataStore.data.pages_favourites.length < UserDataStore.PAGES_SIZE.pages_favourites){
                            UserDataStore.togglePageFavourites(true, page)
                        } else {
                             Dispatcher.trigger("openDialog", {
                                content: _("favouritesLimitReach", [UserDataStore.PAGES_SIZE.pages_favourites]),
                                small: true,
                                buttons: [{
                                    label: _("save"),
                                    onClick: (dialog, modal) => {
                                        modal.close()
                                        UserDataStore.togglePageFavourites(true, page)
                                    }
                                }]
                            })
                        }
                    }
                }
            }.bind(this))
        }

        initDropdown(){
            $(".dropdown-trigger", this.root).each((idx, elem) => {
               let instance = M.Dropdown.getInstance(elem)
               instance && instance.destroy()
               this.initDropdownElement(elem)
            })
        }

        initDropdownElement(elem){
            $(elem).dropdown({
                constrainWidth: false,
                alignment: "right",
                coverTrigger: false
            })
        }

        bindLabelMenuToggle(){
            $(this.root).off("click.resultListLabelMenu", ".dropdown-trigger")
                .on("click.resultListLabelMenu", ".dropdown-trigger", evt => {
                    evt.preventDefault()
                    evt.stopPropagation()
                    if(!M.Dropdown.getInstance(evt.currentTarget)){
                        this.initDropdownElement(evt.currentTarget)
                        $(evt.currentTarget).dropdown("open")
                    }
                })
        }

        bindLabelActions(){
            $(this.root).off("click.resultListLabelAdd", ".dropdown-content .labelAdd")
                .on("click.resultListLabelAdd", ".dropdown-content .labelAdd", function(evt){
                evt.preventDefault()
                evt.stopPropagation()
                if($(evt.currentTarget).hasClass("disabled")){
                    return
                }
                let idx = $(evt.target).closest(".dropdown-content").data("value")
                let page = this.list[idx]
                Dispatcher.trigger("openDialog", {
                    title: _("addLabel"),
                    small: true,
                    showCloseButton: true,
                    tag: "ui-input",
                    buttons: [{
                        label: _("save"),
                        class: "btn-primary",
                        onClick: function(dialog, modal){
                            this.setLabel(dialog.contentTag.getValue().trim(), page)
                            modal.close()
                        }.bind(this)
                    }],
                    opts: {
                        type: "text",
                        maxlength: this.LABEL_SIZE,
                        placeholder: _("addFavouriteLabel")
                    }
                })
            }.bind(this))

            $(this.root).off("click.resultListLabelEdit", ".dropdown-content .labelEdit")
                .on("click.resultListLabelEdit", ".dropdown-content .labelEdit", function(evt){
                evt.preventDefault()
                evt.stopPropagation()
                if($(evt.currentTarget).hasClass("disabled")){
                    return
                }
                let idx = $(evt.target).closest(".dropdown-content").data("value")
                let page = this.list[idx]
                Dispatcher.trigger("openDialog", {
                    title: _("editLabel"),
                    small: true,
                    showCloseButton: true,
                    tag: "ui-input",
                    buttons: [{
                        label: _("save"),
                        class: "btn-primary",
                        onClick: function(dialog, modal){
                            this.setLabel(dialog.contentTag.getValue().trim(), page)
                            modal.close()
                        }.bind(this)
                    }],
                    opts: {
                        type: "text",
                        maxlength: this.LABEL_SIZE,
                        riotValue: page.label
                    }
                })
            }.bind(this))

            $(this.root).off("click.resultListLabelDelete", ".dropdown-content .labelDelete")
                .on("click.resultListLabelDelete", ".dropdown-content .labelDelete", function(evt){
                evt.preventDefault()
                evt.stopPropagation()
                if($(evt.currentTarget).hasClass("disabled")){
                    return
                }
                let idx = $(evt.target).closest(".dropdown-content").data("value")
                let page = this.list[idx]
                Dispatcher.trigger("openDialog", {
                    small: true,
                    showCloseButton: true,
                    content: _("removeLabelConfirmation"),
                    buttons: [{
                        label: _("remove"),
                        class: "btn-primary",
                        onClick: function(dialog, modal){
                            this.setLabel(null, page)
                            modal.close()
                        }.bind(this)
                    }]
                })
            }.bind(this))
        }

        setLabel(value, page){
            if (value && value.length > this.LABEL_SIZE){
                value = value.substring(0, this.LABEL_SIZE)
            }
            UserDataStore.saveLabel(page, value)
            this.update()
        }

        bindActions(){
            this.bindDeleteClick()
            this.bindFavouriteToggle()
            this.bindLabelMenuToggle()
            this.bindLabelActions()
        }

        initGeneratedControls(){
            this.removeTooltips()
            this.initializeTooltips()
            this.initDropdown()
        }

        scheduleGeneratedControlsInit(){
            clearTimeout(this.initBindingsTimeout)
            this.initBindingsTimeout = setTimeout(() => this.initGeneratedControls(), 0)
        }

        listOnShowMore(){
            this.bindActions()
            this.scheduleGeneratedControlsInit()
        }

        this.on("update", this.refreshAttributes)

        this.on("updated", () => {
            this.bindActions()
            this.scheduleGeneratedControlsInit()
        })

        this.on("mount", () => {
            this.bindActions()
            this.scheduleGeneratedControlsInit()
            UserDataStore.on("pages_historyChange", this.update)
            UserDataStore.on("pages_favouritesChange", this.update)
        })

        this.on("before-unmount", () => {
            clearTimeout(this.initBindingsTimeout)
            $(this.root).off(".resultListDelete")
            $(this.root).off(".resultListFavourite")
            $(this.root).off(".resultListLabelMenu")
            $(this.root).off(".resultListLabelAdd")
            $(this.root).off(".resultListLabelEdit")
            $(this.root).off(".resultListLabelDelete")
            UserDataStore.off("pages_historyChange", this.update)
            UserDataStore.off("pages_favouritesChange", this.update)
        })
    </script>
</result-list>
