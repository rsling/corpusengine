<concordance-timeline>
   <div if={isLoading}
         class="center-align">
      <preloader-spinner center={true}/>
   </div>
   <div style="min-height: 400px;">
      <external-text text="timelines"/>
      <div class="buttons mr-4 right-align" if={!isLoading && items.length > 0}>
         <span id="btnToggleViewOpts"
                  class="btn btn-floating btn-flat inline-block vertical-top tooltipped"
                  data-tooltip={_("changeViewOpts")}
                  data-position="top">
               <i class="material-icons notranslate"
                     onclick={onChartSettingsClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("settings")}>
                  settings
               </i>
         </span>
         <span class="btn btn-floating btn-flat inline-block vertical-top tooltipped"
                  data-tooltip={_("download")}
                  data-position="top">
               <i class="material-icons notranslate" onclick={onChartDownloadClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("download")}>
                  cloud_download
               </i>
         </span>
         <div ref="chartSettings"
                  class="chartSettings"
                  style="display: none;">
         <span>
            <ui-checkbox label-id="showAbsFreq"
                  checked={data.t_absfrq}
                  on-change={onAbsfrqChange}></ui-checkbox>
            <ui-checkbox label-id="trimEmptyPeriods"
                  checked={data.t_trimempty}
                  tooltip="trimEmptyPeriodsTip"
                  on-change={onTrimEmptyChange}></ui-checkbox>
         </span>
         <ui-select if={corpus.diachronic.length > 1}
               options={corpus.diachronic}
               classes="mr-10"
               label={_("period")}
               inline={true}
               riot-value={data.t_attr}
               on-change={onAttrChange}></ui-select>
         <ui-slider name="threshold"
               riot-value={data.t_threshold}
               label={_("threshold")}
               left-label="0%"
               right-label="100%"
               tooltip="t_id:wl_r_timelinesthreshold"
               min="0"
               max="100"
               step="1"
               on-change={onThresholdChange}></ui-slider>
         </div>
         <div ref="chartDownloads"
               class="downloads mt-1 align-right"
               style="display: none;">
            <button type="button" 
                  class="btn btn-flat ml-4"
                  onclick={onPNGDownloadClick}>
               <i class="material-icons notranslate">image</i>
               PNG
            </button>
            <button type="button"
                  class="btn btn-flat ml-4"
                  onclick={onSVGDownloadClick}>
               <i class="material-icons notranslate">code</i>
               SVG
            </button>
         </div>
      </div>

      <div if={error}
            class="center-align">
         <h2 class="grey-text">{_("loadingTimelineFailed")}</h2>
         {error}
      </div>
      <div if={!isLoading && !items}>
         <h2 class="grey-text center-align">{_("nothingFound")}</h2>
      </div>
      <div ref="chart"></div>
   </div>

   <script>
      const {Connection, SSEConnection} = require("core/Connection.js")
      const {AppStore} = require("core/AppStore.js")
      this.mixin("feature-child")
      this.mixin("tooltip-mixin")

      this.isLoading = true
      this.items = null

      this.on("before-mount", () => {
         AppStore.loadGoogleCharts()
         this.loadData()
         AppStore.on("GOOGLE_CHARTS_LOADED", this.redrawChart.bind(this))
      })

      this.on("mount", () => {
         window.addEventListener('resize', this.onResizeDebounced)
         this.store.on("search", this.loadData)
      })

      this.on("update", () => {
         if(!window.objectEquals(this.lastConcordanceQuery, this.store.getConcordanceQuery())){
            this.loadData()
         }
      })

      this.on("unmount", () => {
         window.removeEventListener('resize', this.onResizeDebounced)
      })

      this.on("before-unmount", () => {
         this.store.off("search", this.loadData)
         AppStore.off("GOOGLE_CHARTS_LOADED", this.redrawChart.bind(this))
      })

      onAttrChange(attr){
         this.data.t_attr = attr
         this.loadData()
         this.store.updateUrl()
         this.store.saveUserOptions(["t_attr"])
      }

      onAbsfrqChange(absfrq){
         this.data.t_absfrq = absfrq
         this.redrawChart()
         this.store.updateUrl()
         this.store.saveUserOptions(["t_absfrq"])
      }

      onTrimEmptyChange(trimempty){
         this.data.t_trimempty = trimempty
         this.redrawChart()
         this.store.updateUrl()
         this.store.saveUserOptions(["t_trimempty"])
      }

      onThresholdChange(threshold){
         this.data.t_threshold = threshold
         this.loadData()
         this.store.updateUrl()
         this.store.saveUserOptions(["t_threshold"])
      }

      onResizeDebounced(){
         this.timer && clearTimeout(this.timer)
         this.timer = setTimeout(() => {
             clearTimeout(this.timer)
             this.redrawChart()
         }, 200)
      }

      loadData(){
         let query = this.store.getConcordanceQuery()
         query[0].random = 1  // no effect on concordance smaller than 10M, but fixes gaps in bigger concordances
         this.lastConcordanceQuery = query
         this.isLoading = true
         this.error = null
         this.items = null
         this.update()
         SSEConnection.get({
            url: window.config.URL_BONITO + "freqdist",
            data: {
               corpname: this.store.corpus.corpname,
               usesubcorp: this.data.usesubcorp,
               diaattr: this.data.t_attr,
               ctx: "0~0>0",
               wlattr: "lc",
               sse: 1,
               threshold: this.data.t_threshold / 100,
               json: JSON.stringify({
                  concordance_query: query
               })
            },
            message: this.onMessage.bind(this),
            fail: this.onDataFailed.bind(this)
         })
      }

      onMessage(payload){
         this.isLoading = false
         if(payload.error){
            this.error = payload.error
         } else if(payload.freqdist){
            this.items = Object.entries(Object.assign({}, payload.freqdist, payload.removed_freqdist)).filter(item => {
                  return item[0] != "===NONE===" && item[0] != ""
            }).map(item => {
               if(payload.removed_freqdist[item[0]]){
                  return {  // items under threshold, do not show lines in this period in chart
                     w: item[0],
                     frq: null,
                     rel_frq: null
                  }
               } else {
                  return {
                     w: item[0],
                     frq: item[1].frq,
                     rel_frq: item[1].rel_frq
                  }
               }
            })
            this.items.sort((a, b) => {
               return a.w < b.w ? -1 : 1
            })
         }
         this.update()
         this.redrawChart()
      }

      onDataFailed(payload){
         this.error = payload.error
      }

      redrawChart(){
         if(this.items && AppStore.isGoogleChartsLoaded){
            var dataTable = new google.visualization.DataTable()
            dataTable.addColumn("string", _("period"))
            dataTable.addColumn("number", _("relativeFrequency"))
            dataTable.addColumn("number", ":" + _("noData"))
            dataTable.addColumn({type: "string", role: "tooltip"})
            this.data.t_absfrq && dataTable.addColumn("number", _("absoluteFrequency"))
            dataTable.addRows(this.getChartData())

            // TODO: upravit osu Y aby byla vždy >= 0. Pokud jsou všechna data 0, tak se vygeneruje osa pro rel. freq od -1 do 1
            let options = {
               vAxis: {
                  baseline: 0,
                  textStyle: {
                     fontSize: 12
                  }
               },
               hAxis: {
                  textStyle: {
                     fontSize: 12
                  }
               },
               vAxes: [{
                  minValue: 0
               }],
               backgroundColor: {
                  fill:"transparent"
               },
               legend: {
                  position: "bottom"
               },
               focusTarget: "category",
               height: 400,
               chartArea: {
                  left: 70,
                  top: 20,
                  right: this.data.t_absfrq ? 80 : 20,
                  "width": "90%",
                  "height": "75%"
               },
               bar: {
                  groupWidth: "50%"
               }
            }
            options.series = {
                0: {
                    targetAxisIndex: 0,
                    type: "line"
                },
                1: {
                    targetAxisIndex: 0,
                    type: "line",
                    color: "dc3912"
                }
            }

            if(this.data.t_absfrq){
                options.series[2] = {
                    targetAxisIndex: 1,
                    type: "bars",
                    color: "cccccc"
                }
                options.vAxes[0].title = _("relativeFrequency")
                options.vAxes.push({
                    title: _("absoluteFrequency"),
                    minValue: 0
                })
            }

            this.refs.chart.innerHTML = ""
            let chart = new google.visualization.ComboChart(this.refs.chart)
            chart.draw(dataTable, options)
            google.visualization.events.addListener(chart, "select", this.onChartSelect)
            this.chart = chart
         }
      }

      onChartSettingsClick(evt){
         evt.preventUpdate = true
         $(this.refs.chartDownloads).slideUp()
         $(this.refs.chartSettings).slideToggle()
      }

      onChartDownloadClick(evt){
         evt.preventUpdate = true
         $(this.refs.chartSettings).slideUp()
         $(this.refs.chartDownloads).slideToggle()
      }

      onPNGDownloadClick() {
         // Get the chart dimensions
        let chartDiv = this.refs.chart
        let width = chartDiv.offsetWidth
        let height = chartDiv.offsetHeight

        // Get the chart image URI
        let imageURI = this.chart.getImageURI()

        // Create a canvas
        let canvas = document.createElement('canvas')
        let ctx = canvas.getContext('2d')

        // Set canvas dimensions to match the chart
        canvas.width = width
        canvas.height = height

        // Draw a white background
        ctx.fillStyle = 'white'
        ctx.fillRect(0, 0, canvas.width, canvas.height)

        // Create an image element
        let img = new Image()
        img.onload = function () {
          // Draw the chart image on top of the white background
          ctx.drawImage(img, 0, 0)

          // Trigger download
          const link = document.createElement('a')
          link.href = canvas.toDataURL('image/png')
          link.download = 'SkE_download.png'
          link.click()
        }
        img.src = imageURI
      }

      onSVGDownloadClick() {
         let chartDiv = this.refs.chart
         let chartSVG = $('svg', chartDiv)[0]

         // Serialize the SVG content
         const svgData = new XMLSerializer().serializeToString(chartSVG)

         // Create a Blob for the SVG data
         const blob = new Blob([svgData], { type: 'image/svg+xml;charset=utf-8' })

         // Create a download link
         const link = document.createElement('a')
         link.href = URL.createObjectURL(blob)
         link.download = 'SkE_download.svg'

         // Simulate a click to trigger the download
         link.click()

         // Cleanup
         URL.revokeObjectURL(link.href)
      }

      onChartSelect(evt){
         let attrValue = this.getChartData()[this.chart.getSelection()[0].row][0]
         let tmp = this.data.t_attr.split(".")
         Dispatcher.trigger("FEATURE_TOOLBAR_HIDE_OPTIONS")

         this.store.filter({
            pnfilter: "p",
            inclkwic: true,
            filfpos: "0",
            filtpos: "0",
            cql: `[] within <${tmp[0]} ${tmp[1]}="${window.escapeCharacters(attrValue, '"\\')}" />`,
            queryselector: "cqlrow"
         })
      }

      getChartData(word){
         let items = this.items
         if(this.data.t_trimempty){
            let fromIdx = items.findIndex(i => i.frq !== null)
            let toIdx = items.findLastIndex(i => i.frq !== null)
            items = items.slice(fromIdx, toIdx + 1)
         }
         return items.map(item => {
            let noData = item.frq == null ? 0 : null
            if(this.data.t_absfrq){
               return [item.w, item.rel_frq, noData, noData === null ? "" : " ", item.frq]
            } else {
               return [item.w, item.rel_frq, noData, noData === null ? "" : " ", ]
            }
         })
      }
   </script>

   <style scoped>
      .chartSettings{
         display: flex;
         gap: 30px;
         flex-wrap: wrap;
         align-items: top;
         justify-content: right;
      }
      .buttons i{
         color: var(--blue-800);
         vertical-align: bottom;
      }
   </style>
</concordance-timeline>
